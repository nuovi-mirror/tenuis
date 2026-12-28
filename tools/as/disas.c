#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>
#include "vm.h"

static word stored_count;	/* data words held in the file */
#include "disas.h"

void die (const char *format, ...) {
	va_list args;

	fprintf(stderr, "%s: ", prog);
	va_start(args, format);
	vfprintf(stderr, format, args);
	va_end(args);
	fputc('\n', stderr);
	exit(EXIT_FAILURE);
}

void *xalloc (size_t n) {
	void *p = calloc(n ? n : 1, 1);

	if (!p) die("out of memory");
	return p;
}

word rd32 (const unsigned char *p) {
	return ((word)p[0] << 24) | ((word)p[1] << 16) | ((word)p[2] << 8) | (word)p[3];
}

int target_index (const struct opinfo *op) {
	size_t n = strlen(op->operands);

	if (n == 0 || op->operands[n - 1] != 'l') return -1;

	if (strncmp(op->name, "JMP", 3) == 0 || strncmp(op->name, "FJMP", 4) == 0 ||
		strncmp(op->name, "FUJMP", 5) == 0 ||
		strncmp(op->name, "FLOOPNZ", 7) == 0 || strncmp(op->name, "DROP", 4) == 0 ||
		strncmp(op->name, "SPAWN", 5) == 0 ||
		strcmp(op->name, "FLOOPINCRRL") == 0 || strcmp(op->name, "FULOOPINCRRL") == 0 ||
		strcmp(op->name, "CALLL") == 0)
		return (int)n - 1;

	return -1;
}

/* calls name two places: the return address, and before it the target */
int is_target (const struct opinfo *op, int i) {
	int t = target_index(op);

	if (i == t) return 1;
	return t > 0 && i == t - 1 && op->operands[i] == 'l' &&
		strncmp(op->name, "FCALL", 5) == 0 && isdigit((unsigned char)op->name[5]);
}

int sym_rank (const struct sym *s) {
	return strstr(s->name, "__") != NULL;
}

int sym_cmp (const void *a, const void *b) {
	const struct sym *x = a;
	const struct sym *y = b;

	if (x->addr != y->addr) return x->addr < y->addr ? -1 : 1;
	if (x->data != y->data) return x->data - y->data;
	if (sym_rank(x) != sym_rank(y)) return sym_rank(x) - sym_rank(y);

	return strcmp(x->name, y->name);
}

void add_sym (word addr, int isdata, const char *name) {
	if (nsyms == capsyms) {
		capsyms = capsyms ? capsyms * 2 : 64;
		syms = realloc(syms, capsyms * sizeof(*syms));
		if (!syms) die("out of memory");
	}

	syms[nsyms].addr = addr;
	syms[nsyms].data = isdata;
	syms[nsyms].placed = 0;
	syms[nsyms].name = strdup(name);
	if (!syms[nsyms].name) die("out of memory");
	nsyms++;
}

void load_map (const char *path) {
	FILE *f = fopen(path, "r");
	char line[1024];
	unsigned long lineno = 0;

	if (!f) {
		perror(path);
		exit(EXIT_FAILURE);
	}

	while (fgets(line, sizeof(line), f)) {
		unsigned int addr;
		char type;
		char name[MAXNAME];
		char *p = line;

		lineno++;
		while (isspace((unsigned char)*p)) p++;
		if (*p == '\0' || *p == '#') continue;

		if (sscanf(p, "%x %c %255s", &addr, &type, name) != 3 || (type != 'c' && type != 'd')) {
			fprintf(stderr, "%s: %s:%lu: bad symbol map line, skipped\n", prog, path, lineno);
			continue;
		}

		add_sym((word)addr, type == 'd', name);
	}

	fclose(f);
}

/* index of the first symbol at or above addr */
size_t first_at (word addr) {
	size_t lo = 0, hi = nsyms;

	while (lo < hi) {
		size_t mid = lo + (hi - lo) / 2;

		if (syms[mid].addr < addr) lo = mid + 1;
		else hi = mid;
	}

	return lo;
}

/* finds the first symbol at addr that is written out, preferring a data
 * symbol when prefer_data is set and a code symbol otherwise */
const struct sym *find_sym (word addr, int prefer_data) {
	size_t lo = first_at(addr);
	const struct sym *any = NULL;

	for (; lo < nsyms && syms[lo].addr == addr; lo++) {
		if (!syms[lo].placed) continue;
		if (syms[lo].data == prefer_data) return &syms[lo];
		if (!any) any = &syms[lo];
	}

	return any;
}

/* the nearest placed symbol at or below addr in the same region */
const struct sym *near_sym (word addr, int isdata) {
	size_t lo = 0, hi = nsyms;

	while (lo < hi) {
		size_t mid = lo + (hi - lo) / 2;

		if (syms[mid].addr <= addr) lo = mid + 1;
		else hi = mid;
	}

	while (lo > 0) {
		lo--;
		if (!syms[lo].placed || syms[lo].data != isdata) continue;
		return &syms[lo];
	}

	return NULL;
}

void fmt_literal (word v, char *out, size_t n) {
	if (v <= 9) snprintf(out, n, "%u", (unsigned)v);
	else if ((sword)v >= -256 && (sword)v < 0) snprintf(out, n, "%d", (int)(sword)v);
	else snprintf(out, n, "0x%X", (unsigned)v);
}

/* ascii for a data word that looks like text, else an empty string */
void fmt_text (word v, char *out, size_t n) {
	char buf[32];
	size_t len = 0;
	int printable = 0;

	for (int i = 3; i >= 0; i--) {
		unsigned char c = (unsigned char)(v >> (8 * i));

		if (c >= 0x20 && c < 0x7F) {
			if (c == '"' || c == '\\') buf[len++] = '\\';
			buf[len++] = (char)c;
			printable++;
		} else if (c == '\n' || c == '\t' || c == '\r' || c == 0) {
			buf[len++] = '\\';
			buf[len++] = c == '\n' ? 'n' : c == '\t' ? 't' : c == '\r' ? 'r' : '0';
		} else {
			out[0] = '\0';
			return;
		}
	}

	buf[len] = '\0';
	if (printable < 2) out[0] = '\0';
	else snprintf(out, n, "\"%s\"", buf);
}

void print_labels (FILE *out, word addr, int isdata) {
	size_t lo = first_at(addr);

	for (; lo < nsyms && syms[lo].addr == addr; lo++)
		if (syms[lo].placed && syms[lo].data == isdata) fprintf(out, "%s:\n", syms[lo].name);
}

int has_labels (word addr, int isdata) {
	for (size_t i = first_at(addr); i < nsyms && syms[i].addr == addr; i++)
		if (syms[i].placed && syms[i].data == isdata) return 1;

	return 0;
}

void read_program (const char *path) {
	FILE *f = strcmp(path, "-") == 0 ? stdin : fopen(path, "rb");
	size_t cap = 1 << 16, len = 0;
	unsigned char *buf = xalloc(cap);

	if (!f) {
		perror(path);
		exit(EXIT_FAILURE);
	}

	for (;;) {
		size_t got;

		if (len == cap) {
			cap *= 2;
			buf = realloc(buf, cap);
			if (!buf) die("out of memory");
		}

		got = fread(buf + len, 1, cap - len, f);
		if (got == 0) break;
		len += got;
	}

	if (f != stdin) fclose(f);

	if (len < VMHEADERWORDS * 4) die("%s: too short to be a Tenuis program", path);

	size_t nwords = len / 4;

	words = xalloc(nwords * sizeof(word));
	for (size_t i = 0; i < nwords; i++) words[i] = rd32(buf + i * 4);
	free(buf);

	if (words[0] != VMMAGIC) die("%s: bad magic number, not a Tenuis program", path);
	if (words[1] != VMVERSION) die("%s: unsupported bytecode version %u", path, (unsigned)words[1]);
	if (words[2] != VMHEADERWORDS) die("%s: unexpected header size %u", path, (unsigned)words[2]);

	code_count = words[4];
	data_count = words[5];

	if ((unsigned long long)VMHEADERWORDS + code_count + data_count > nwords)
		die("%s: truncated, the header wants %llu words but the file has %zu", path,
			(unsigned long long)VMHEADERWORDS + code_count + data_count, nwords);

	/* put the zero region back after the stored data */
	stored_count = data_count;
	if (words[11] > words[8]) die("%s: zero region is larger than the program memory", path);
	if (words[11]) {
		size_t used = (size_t)VMHEADERWORDS + code_count + data_count;
		word *full = xalloc((used + words[11]) * sizeof(word));
		memset(full, 0, (used + words[11]) * sizeof(word));
		memcpy(full, words, used * sizeof(word));
		free(words);
		words = full;
		data_count += words[11];
	}

	code = words + VMHEADERWORDS;
	data = code + code_count;
}

/* pass 1: find where instructions start */
void scan_code (void) {
	word pc = 0;

	kind = xalloc(code_count);

	while (pc < code_count) {
		word opcode = code[pc];
		const struct opinfo *op = opcode < OPLIMIT ? byopcode[opcode] : NULL;
		word size = op ? 1 + (word)strlen(op->operands) : 1;

		if (!op || size > code_count - pc) {
			kind[pc++] = 2;
			continue;
		}

		kind[pc] = 1;
		pc += size;
	}
}

/* names jump targets (and the entry point) that the map has no symbol for */
void add_target_labels (word entry) {
	size_t before = nsyms;
	unsigned char *seen = xalloc((size_t)code_count + 1);
	char name[32];

	if (entry < code_count && kind[entry] == 1) seen[entry] = 1;

	for (word pc = 0; pc < code_count;) {
		if (kind[pc] != 1) {
			pc++;
			continue;
		}

		const struct opinfo *op = byopcode[code[pc]];
		for (int t = 0; op->operands[t]; t++) {
			if (!is_target(op, t)) continue;

			word dest = code[pc + 1 + (word)t];

			if (dest < code_count && kind[dest] == 1) seen[dest] = 1;
		}

		pc += 1 + (word)strlen(op->operands);
	}

	for (word a = 0; a < code_count; a++) {
		int named = 0;

		if (!seen[a]) continue;

		for (size_t i = 0; i < before; i++)
			if (syms[i].addr == a && !syms[i].data) named = 1;

		if (named) continue;

		snprintf(name, sizeof(name), "L_%08X", (unsigned)a);
		add_sym(a, 0, name);
	}

	free(seen);
}

/* decides which symbols get a label line: the ones the output can
 * express. the rest are reported and left out */
void place_symbols (void) {
	unsigned long long total = (unsigned long long)code_count + data_count;

	for (size_t i = 0; i < nsyms; i++) {
		struct sym *s = &syms[i];

		if (!s->data) {
			if (s->addr == code_count || (s->addr < code_count && kind[s->addr] != 0)) s->placed = 1;
			else if (s->addr < code_count)
				fprintf(stderr, "%s: warning: %s (0x%X) falls inside an instruction, left out\n", prog, s->name, (unsigned)s->addr);
			else fprintf(stderr, "%s: warning: code symbol %s (0x%X) is past the end of the code, left out\n", prog, s->name, (unsigned)s->addr);
		} else {
			if (s->addr >= code_count && s->addr <= total) s->placed = 1;
			else fprintf(stderr, "%s: warning: data symbol %s (0x%X) is outside the data section, left out\n", prog, s->name, (unsigned)s->addr);
		}
	}
}

void print_header (FILE *out, const char *path, word entry) {
	const struct sym *e = entry < code_count ? find_sym(entry, 0) : NULL;
	unsigned long long total = (unsigned long long)code_count + data_count;

	fprintf(out, "; disassembled from %s\n", strcmp(path, "-") == 0 ? "stdin" : path);

	for (int i = 3; i < (int)VMHEADERWORDS; i++)
		if ((i == 3 || i == 7 || i >= 12) && words[i] != 0)
			fprintf(stderr, "%s: warning: reserved header word %d is 0x%X, not kept\n", prog, i, (unsigned)words[i]);

	if (e) fprintf(out, "entry %s\n", e->name);
	else fprintf(out, "entry 0x%X\n", (unsigned)entry);

	fprintf(out, "heap %u\n", (unsigned)words[8]);
	if ((unsigned long long)words[9] != total) fprintf(out, "stack %u\n", (unsigned)words[9]);
	if (words[10] != 0) fprintf(out, "multi\n");
	fputc('\n', out);
}

void print_instruction (FILE *out, word pc) {
	const struct opinfo *op = byopcode[code[pc]];
	size_t nops = strlen(op->operands);
	char line[4096];
	char notes[512];
	size_t len = 0;
	size_t nlen = 0;

	notes[0] = '\0';

	for (char *p = (char *)op->name; *p; p++) line[len++] = (char)tolower((unsigned char)*p);

	for (size_t i = 0; i < nops; i++) {
		word v = code[pc + 1 + (word)i];
		char text[MAXNAME + 32];
		const struct sym *s;

		line[len++] = i == 0 ? ' ' : ',';
		if (i > 0) line[len++] = ' ';

		switch (op->operands[i]) {
		case 'r':
			snprintf(text, sizeof(text), "r%u", (unsigned)v);
			if (v > 63) nlen += (size_t)snprintf(notes + nlen, sizeof(notes) - nlen, " invalid register");
			break;

		case 'd':
			snprintf(text, sizeof(text), "d%u", (unsigned)v);
			if (v >= VMNDREGS) nlen += (size_t)snprintf(notes + nlen, sizeof(notes) - nlen, " invalid double register");
			break;

		case 'h':
			s = find_sym(v, 1);

			if (s) snprintf(text, sizeof(text), "%s", s->name);
			else {
				snprintf(text, sizeof(text), "0x%X", (unsigned)v);
				s = near_sym(v, v >= code_count);

				/* an address inside a labelled block: name it in a note, since the
				 * assembler has no label+offset form */
				if (s && v >= code_count && v < (unsigned long long)code_count + data_count)
					nlen += (size_t)snprintf(notes + nlen, sizeof(notes) - nlen, " %s+%u", s->name, (unsigned)(v - s->addr));
			}
			break;

		default:	/* 'l' */
			if (is_target(op, (int)i) && (s = find_sym(v, 0)) != NULL) snprintf(text, sizeof(text), "%s", s->name);
			else {
				fmt_literal(v, text, sizeof(text));

				/* a literal that equals a label is probably that label's address */
				if (!is_target(op, (int)i) && v >= 0x100 && (s = find_sym(v, v >= code_count)) != NULL)
					nlen += (size_t)snprintf(notes + nlen, sizeof(notes) - nlen, " =%s", s->name);
			}
			break;
		}

		len += (size_t)snprintf(line + len, sizeof(line) - len, "%s", text);
	}

	line[len] = '\0';
	fprintf(out, "\t%s", line);

	if (opt_listing || nlen) {
		fprintf(out, "\t\t;");

		if (opt_listing) {
			fprintf(out, " %08X:", (unsigned)pc);
			for (size_t i = 0; i <= nops; i++) fprintf(out, " %08X", (unsigned)code[pc + (word)i]);
			if (nlen) fprintf(out, " |");
		}

		fprintf(out, "%s", notes);
	}

	fputc('\n', out);
}

void print_code (FILE *out) {
	word pc = 0;
	int need_org = 0;

	while (pc < code_count) {
		/* skipped words leave the assembler's position behind, so move it
		 * before the next thing that is written; a run of them needs one move */
		if (need_org && (kind[pc] != 2 || has_labels(pc, 0))) {
			fprintf(out, "\t.org 0x%X\n", (unsigned)pc);
			need_org = 0;
		}

		print_labels(out, pc, 0);

		if (kind[pc] == 2) {
			fprintf(out, "\t; .word 0x%08X (not an instruction, skipped)\n", (unsigned)code[pc]);
			pc++;
			need_org = 1;
			continue;
		}

		print_instruction(out, pc);

		/* labels that point into the middle of this instruction */
		word size = 1 + (word)strlen(byopcode[code[pc]]->operands);

		for (word a = pc + 1; a < pc + size; a++)
			for (size_t i = first_at(a); i < nsyms && syms[i].addr == a; i++)
				if (!syms[i].data)
					fprintf(out, "\t; %s = 0x%X (inside the instruction above)\n", syms[i].name, (unsigned)a);

		pc += size;
	}

	if (need_org) fprintf(out, "\t.org 0x%X\n", (unsigned)code_count);
	print_labels(out, code_count, 0);
}

void print_data (FILE *out) {
	int any_label = 0;
	unsigned long long total = (unsigned long long)code_count + data_count;

	for (size_t i = 0; i < nsyms; i++)
		if (syms[i].placed && syms[i].data) any_label = 1;

	if (data_count == 0 && !any_label) return;

	fprintf(out, "\n.data\n");
	if (words[11]) fprintf(out, "zerokeep\n");

	for (word i = 0; i < data_count;) {
		word abs = code_count + i;
		word run = 1;
		char text[64];

		if (words[11] && i == stored_count) fprintf(out, "zeromove\n");
		print_labels(out, abs, 1);

		/* a run of equal words with no label inside collapses to one line */
		while (i + run < data_count && i + run != stored_count && data[i + run] == data[i] && !find_sym(abs + run, 1)) run++;

		if (run >= 4) {
			char lit[32];

			fmt_literal(data[i], lit, sizeof(lit));
			fprintf(out, "\t.word x%u %s\n", (unsigned)run, lit);
			i += run;
			continue;
		}

		fmt_text(data[i], text, sizeof(text));

		if (text[0]) fprintf(out, "\t.word 0x%08X\t\t; %s\n", (unsigned)data[i], text);
		else fprintf(out, "\t.word 0x%08X\n", (unsigned)data[i]);
		i++;
	}

	print_labels(out, (word)total, 1);
}

void usage (void) {
	fprintf(stderr, "usage: %s [-m symbolmap] [-l] [-a] [-o output.asm] program.bin\n", prog);
	fprintf(stderr, "\t-m file\tread the symbol map written by `as -s`\n");
	fprintf(stderr, "\t-l\tname jump targets that have no symbol (L_xxxxxxxx)\n");
	fprintf(stderr, "\t-a\tshow each instruction's address and raw words in a comment\n");
	fprintf(stderr, "\t-o file\twrite to file instead of stdout\n");
	exit(EXIT_FAILURE);
}

int main (int argc, char **argv) {
	const char *mapfile = NULL;
	const char *outfile = NULL;
	const char *input = NULL;
	FILE *out = stdout;

	prog = argv[0];

	for (size_t i = 0; i < sizeof(optable) / sizeof(optable[0]); i++) {
		if (optable[i].opcode >= OPLIMIT) die("opcode 0x%X is too large for the decoder table", (unsigned)optable[i].opcode);
		if (!byopcode[optable[i].opcode]) byopcode[optable[i].opcode] = &optable[i];
	}

	for (int i = 1; i < argc; i++) {
		if (strcmp(argv[i], "-m") == 0 || strcmp(argv[i], "-o") == 0) {
			if (i + 1 >= argc) usage();
			if (argv[i][1] == 'm') mapfile = argv[++i];
			else outfile = argv[++i];
		} else if (strcmp(argv[i], "-l") == 0) opt_labels = 1;
		else if (strcmp(argv[i], "-a") == 0) opt_listing = 1;
		else if (argv[i][0] == '-' && argv[i][1] != '\0') usage();
		else if (!input) input = argv[i];
		else usage();
	}

	if (!input) usage();

	read_program(input);
	if (mapfile) load_map(mapfile);

	scan_code();

	word entry = words[6];

	if (entry >= code_count || kind[entry] != 1)
		fprintf(stderr, "%s: warning: the entry point 0x%X is not the start of an instruction\n", prog, (unsigned)entry);

	if (opt_labels) add_target_labels(entry);

	qsort(syms, nsyms, sizeof(*syms), sym_cmp);
	place_symbols();

	if (outfile && !(out = fopen(outfile, "w"))) {
		perror(outfile);
		exit(EXIT_FAILURE);
	}

	print_header(out, input, entry);
	print_code(out);
	print_data(out);

	if (ferror(out) || (out != stdout && fclose(out) != 0)) die("failed to write the output");

	return EXIT_SUCCESS;
}
