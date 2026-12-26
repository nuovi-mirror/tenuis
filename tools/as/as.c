#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include "vm.h"
#include "as.h"
#include "helper.h"

int mnemonic_matches(const char *name, const char *mnemonic) {
	for (; *name && *mnemonic; name++, mnemonic++)
		if (tolower((unsigned char)*name) != (unsigned char)*mnemonic) return 0;

	return !*name && !*mnemonic;
}

struct opcode_info *find_opcode(const char *mnemonic) {
	for (size_t i = 0; i < opcode_count; i++)
		if (mnemonic_matches(opcode_table[i].name, mnemonic))
			return &opcode_table[i];

	return NULL;
}

int instruction_size(const char *mnemonic) {
	const struct opcode_info *info = find_opcode(mnemonic);

	if (!info) return -1;
	return 1 + (int)strlen(info->operands);
}

void parse_word_operand(const char *text, struct word_operand *op) {
	const char *literal = text;
	int repeated = 0;

	memset(op, 0, sizeof(*op));
	op->count = 1;

	if (*literal == 'x') {
		literal++;

		if (!isdigit((unsigned char)*literal))
			asm_error("invalid .word repeat count");

		char *end;
		errno = 0;
		unsigned long n = strtoul(literal, &end, 10);

		if (errno == ERANGE || !isspace((unsigned char)*end) || n == 0 || n > (unsigned long)(word)~(word)0)
			asm_error("invalid .word repeat count");

		op->count = n;
		repeated = 1;

		while (isspace((unsigned char)*end)) end++;
		literal = end;
	}

	if (repeated && *literal == '"') {
		byte *bytes = malloc(strlen(literal) + 1);
		if (!bytes) asm_error("out of memory");

		long length = parse_string_bytes(literal, bytes);
		if (length < 0) asm_error("invalid .word string");

		unsigned long nwords = ((unsigned long)length + 3) / 4;
		if (nwords > op->count) asm_error(".word string is longer than its repeat count");

		op->words = calloc(nwords ? nwords : 1, sizeof(word));
		if (!op->words) asm_error("out of memory");

		for (long i = 0; i < length; i++)
			op->words[i / 4] |= (word)bytes[i] << (24 - 8 * (i % 4));

		op->nwords = nwords;
		free(bytes);
		return;
	}

	if (!parse_literal(literal, &op->value))
		asm_error("invalid .word literal");
}

void sbuf_add(struct sbuf *b, const char *text, unsigned long n) {
	if (b->len + n + 1 > b->cap) {
		unsigned long cap = b->cap ? b->cap : 256;

		while (cap < b->len + n + 1) {
			if (cap > ((unsigned long)-1) / 2) asm_error("input too large");
			cap *= 2;
		}

		char *p = realloc(b->data, cap);
		if (!p) asm_error("out of memory");

		b->data = p;
		b->cap = cap;
	}

	memcpy(b->data + b->len, text, n);
	b->len += n;
	b->data[b->len] = '\0';
}

char *copy_text(const char *s, unsigned long n) {
	char *p = malloc(n + 1);
	if (!p) asm_error("out of memory");

	memcpy(p, s, n);
	p[n] = '\0';
	return p;
}

const struct define *find_define(const char *name, unsigned long len) {
	for (unsigned long i = 0; i < define_count; i++)
		if (strlen(defines[i].name) == len && memcmp(defines[i].name, name, len) == 0)
			return &defines[i];

	return NULL;
}

const struct macro *find_macro(const char *name, unsigned long len) {
	for (unsigned long i = 0; i < macro_count; i++)
		if (strlen(macros[i].name) == len && memcmp(macros[i].name, name, len) == 0)
			return &macros[i];

	return NULL;
}

void expand_defines(const char *s, struct sbuf *out) {
	unsigned long i = 0;

	while (s[i]) {
		if (s[i] == '"') {
			unsigned long start = i++;

			while (s[i] && s[i] != '"') {
				if (s[i] == '\\' && s[i + 1]) i++;
				i++;
			}

			if (s[i] == '"') i++;
			sbuf_add(out, s + start, i - start);
			continue;
		}

		if (is_identifier_char(s[i])) {
			unsigned long start = i;

			while (is_identifier_char(s[i])) i++;

			int word = is_identifier_start(s[start]) && (start == 0 || s[start - 1] != '.');
			const struct define *d = word ? find_define(s + start, i - start) : NULL;

			if (d) sbuf_add(out, d->value, strlen(d->value));
			else sbuf_add(out, s + start, i - start);
			continue;
		}

		sbuf_add(out, s + i, 1);
		i++;
	}
}

void check_name(const char *name, const char *what) {
	const char *reserved[] = { "entry", "heap", "stack", "multi", "zeromove", "zerokeep", NULL };
	char lower[MAX_LABEL_LEN];
	char msg[128];
	word n;

	if (!valid_identifier(name)) {
		snprintf(msg, sizeof(msg), "invalid %s", what);
		asm_error(msg);
	}

	if (strlen(name) >= MAX_LABEL_LEN) {
		snprintf(msg, sizeof(msg), "%s too long", what);
		asm_error(msg);
	}

	for (unsigned long i = 0; name[i]; i++) lower[i] = (char)tolower((unsigned char)name[i]);
	lower[strlen(name)] = '\0';

	if (find_opcode(lower)) {
		snprintf(msg, sizeof(msg), "%s conflicts with an instruction", what);
		asm_error(msg);
	}

	if (parse_register(name, &n) || parse_dregister(name, &n)) {
		snprintf(msg, sizeof(msg), "%s conflicts with a register", what);
		asm_error(msg);
	}

	for (int i = 0; reserved[i]; i++)
		if (strcmp(lower, reserved[i]) == 0) {
			snprintf(msg, sizeof(msg), "%s conflicts with a directive", what);
			asm_error(msg);
		}
}

void add_define(const char *name, const char *value) {
	check_name(name, "define name");

	if (find_define(name, strlen(name)) || find_macro(name, strlen(name))) asm_error("duplicate define");
	if (define_count >= MAX_DEFINES) asm_error("too many defines");

	struct sbuf expanded = { NULL, 0, 0 };
	sbuf_add(&expanded, "", 0);
	expand_defines(value, &expanded);

	strcpy(defines[define_count].name, name);
	defines[define_count].value = expanded.data;
	define_count++;
}

int take_continuation(char *p) {
	unsigned long n = strlen(p);

	if (n > 0 && p[n - 1] == '\\') {
		p[n - 1] = '\0';
		return 1;
	}

	return 0;
}

char *take_line(const char **cursor) {
	const char *end = strchr(*cursor, '\n');
	unsigned long len = end ? (unsigned long)(end - *cursor) : strlen(*cursor);
	char *line = copy_text(*cursor, len);

	*cursor = end ? end + 1 : *cursor + len;
	return line;
}

void add_body_line(struct macro *m, unsigned long *cap, const char *text) {
	while (isspace((unsigned char)*text)) text++;

	unsigned long len = strlen(text);
	while (len > 0 && isspace((unsigned char)text[len - 1])) len--;

	if (len == 0) return;

	if ((unsigned long)m->nlines >= *cap) {
		*cap = *cap ? *cap * 2 : 8;

		char **lines = realloc(m->lines, *cap * sizeof(char *));
		if (!lines) asm_error("out of memory");
		m->lines = lines;
	}

	m->lines[m->nlines++] = copy_text(text, len);
}

unsigned long define_macro(const char *name, char *params, char *first, int continued, const char **cursor) {
	unsigned long consumed = 0;
	unsigned long cap = 0;

	if (macro_count >= MAX_MACROS) asm_error("too many macros");

	struct macro *m = &macros[macro_count];
	memset(m, 0, sizeof(*m));

	check_name(name, "define name");
	if (find_define(name, strlen(name)) || find_macro(name, strlen(name))) asm_error("duplicate define");
	strcpy(m->name, name);

	char *t = trim(params);

	if (*t) {
		char *start = t;

		for (;;) {
			char *comma = strchr(start, ',');
			if (comma) *comma = '\0';

			char *param = trim(start);

			if (!*param) asm_error("empty macro parameter");
			if (m->nparams >= MAX_PARAMS) asm_error("too many macro parameters");

			check_name(param, "macro parameter");

			for (int i = 0; i < m->nparams; i++)
				if (strcmp(m->params[i], param) == 0) asm_error("duplicate macro parameter");

			strcpy(m->params[m->nparams++], param);

			if (!comma) break;
			start = comma + 1;
		}
	}

	add_body_line(m, &cap, first);
	while (continued) {
		if (!**cursor) asm_error("unterminated macro definition");

		char *line = take_line(cursor);
		consumed++;

		strip_comment(line);
		char *p = trim(line);

		continued = take_continuation(p);
		add_body_line(m, &cap, p);
		free(line);
	}

	if (m->nlines == 0) asm_error("macro has no body");

	macro_count++;
	return consumed;
}

const char *find_call_end(const char *open) {
	int depth = 0;
	int quoted = 0;
	int escaped = 0;

	for (const char *q = open; *q; q++) {
		if (escaped) { escaped = 0; continue; }
		if (quoted && *q == '\\') { escaped = 1; continue; }
		if (*q == '"') { quoted = !quoted; continue; }

		if (!quoted) {
			if (*q == '(') depth++;
			else if (*q == ')' && --depth == 0) return q;
		}
	}

	return NULL;
}

int split_args(const char *text, char **args) {
	int n = 0;
	int depth = 0;
	int quoted = 0;
	int escaped = 0;
	const char *start = text;

	for (const char *q = text; ; q++) {
		char c = *q;

		if (c == '\0' || (!quoted && depth == 0 && c == ',')) {
			if (quoted) asm_error("unterminated string literal");
			if (n >= MAX_PARAMS) asm_error("too many macro arguments");

			char *copy = copy_text(start, (unsigned long)(q - start));
			char *arg = trim(copy);

			if (!*arg) asm_error("empty macro argument");

			args[n++] = copy_text(arg, strlen(arg));
			free(copy);

			if (c == '\0') break;
			start = q + 1;
			continue;
		}

		if (escaped) { escaped = 0; continue; }
		if (quoted && c == '\\') { escaped = 1; continue; }
		if (c == '"') { quoted = !quoted; continue; }

		if (!quoted) {
			if (c == '(') depth++;
			else if (c == ')') depth--;
		}
	}

	return n;
}

void expand_body_line(const char *s, const struct macro *m, char **args, unsigned long unique, struct sbuf *out) {
	unsigned long i = 0;

	while (s[i]) {
		if (s[i] == '"') {
			unsigned long start = i++;

			while (s[i] && s[i] != '"') {
				if (s[i] == '\\' && s[i + 1]) i++;
				i++;
			}

			if (s[i] == '"') i++;
			sbuf_add(out, s + start, i - start);
			continue;
		}

		if (s[i] == '@') {
			char buf[32];
			int n = snprintf(buf, sizeof(buf), "__%lu", unique);

			sbuf_add(out, buf, (unsigned long)n);
			i++;
			continue;
		}

		if (is_identifier_char(s[i])) {
			unsigned long start = i;
			int found = -1;

			while (is_identifier_char(s[i])) i++;

			if (is_identifier_start(s[start]) && (start == 0 || s[start - 1] != '.'))
				for (int k = 0; k < m->nparams; k++)
					if (strlen(m->params[k]) == i - start && memcmp(m->params[k], s + start, i - start) == 0)
						found = k;

			if (found >= 0) sbuf_add(out, args[found], strlen(args[found]));
			else sbuf_add(out, s + start, i - start);
			continue;
		}

		sbuf_add(out, s + i, 1);
		i++;
	}
}


void call_macro(const struct macro *m, const char *argtext, int depth, struct sbuf *out) {
	char *args[MAX_PARAMS];
	int n = 0;

	if (depth >= MAX_MACRO_DEPTH) asm_error("macro expansion too deep");
	if (++macro_expansions > MAX_MACRO_EXPANSIONS) asm_error("too many macro expansions");

	unsigned long unique = ++macro_unique;

	char *copy = copy_text(argtext, strlen(argtext));
	char *text = trim(copy);

	if (*text) n = split_args(text, args);
	free(copy);

	if (n != m->nparams) {
		char msg[MAX_LABEL_LEN + 64];

		snprintf(msg, sizeof(msg), "macro %s expects %d argument(s)", m->name, m->nparams);
		asm_error(msg);
	}

	for (int i = 0; i < m->nlines; i++) {
		struct sbuf line = { NULL, 0, 0 };

		sbuf_add(&line, "", 0);
		expand_body_line(m->lines[i], m, args, unique, &line);
		expand_line(line.data, depth + 1, out);
		free(line.data);
	}

	for (int i = 0; i < n; i++) free(args[i]);
}

void expand_line(const char *s, int depth, struct sbuf *out) {
	unsigned long i = 0;
	const char *rest = s;
	unsigned long label_len = 0;

	while (is_identifier_char(s[i])) i++;
	if (i > 0 && s[i] == ':') {
		label_len = i + 1;
		rest = s + label_len;
		while (isspace((unsigned char)*rest)) rest++;
	}

	unsigned long j = 0;

	if (is_identifier_start(rest[0]))
		while (is_identifier_char(rest[j])) j++;

	if (j > 0) {
		const struct macro *m = find_macro(rest, j);

		if (m) {
			const char *p = rest + j;
			while (isspace((unsigned char)*p)) p++;

			if (*p == '(') {
				const char *close = find_call_end(p);
				if (!close) asm_error("unterminated macro call");

				const char *after = close + 1;
				while (isspace((unsigned char)*after)) after++;
				if (*after) asm_error("a macro call must be the whole statement");

				if (label_len) {
					sbuf_add(out, s, label_len);
					sbuf_add(out, "\n", 1);
				}

				char *argtext = copy_text(p + 1, (unsigned long)(close - p - 1));
				call_macro(m, argtext, depth, out);
				free(argtext);
				return;
			}
		}
	}

	expand_defines(s, out);
	sbuf_add(out, "\n", 1);
}

char *preprocess(const char *source) {
	struct sbuf out = { NULL, 0, 0 };
	const char *cursor = source;

	sbuf_add(&out, "", 0);

	while (*cursor) {
		char *line = take_line(&cursor);

		strip_comment(line);
		char *p = trim(line);

		if (strncmp(p, ".define", 7) == 0 && (p[7] == '\0' || isspace((unsigned char)p[7]))) {
			unsigned long extra = 0;
			char *rest = trim(p + 7);
			int continued = take_continuation(rest);

			if (continued) rest = trim(rest);

			char *name_end = rest;
			while (*name_end && !isspace((unsigned char)*name_end) && *name_end != '(') name_end++;

			if (name_end == rest) asm_error(".define requires a name and a value");

			if (*name_end == '(') {
				char *close = strchr(name_end, ')');
				if (!close) asm_error("unterminated macro parameter list");

				*name_end = '\0';
				*close = '\0';

				extra = define_macro(rest, name_end + 1, trim(close + 1), continued, &cursor);
			} else {
				if (continued) asm_error("only a macro with parameters can continue onto the next line");

				char *value = name_end;

				if (*value) {
					*name_end = '\0';
					value = trim(name_end + 1);
				}

				if (!*value) asm_error(".define requires a name and a value");
				add_define(rest, value);
			}

			for (unsigned long k = 0; k <= extra; k++) sbuf_add(&out, "\n", 1);
		} else
			expand_line(p, 0, &out);

		free(line);
	}

	return out.data;
}

word resolve_org(const char *operand, word pos, word base) {
	word n;

	if (operand[0] == '+') {
		if (!parse_number(operand + 1, &n)) asm_error("invalid .org offset");
		if (n > (word)~(word)0 - pos) asm_error(".org offset is too large");

		return pos + n;
	}

	if (operand[0] == '-') {
		if (!parse_number(operand + 1, &n)) asm_error("invalid .org offset");
		if (n > pos) asm_error(".org moves before the start of the segment");

		return pos - n;
	}

	if (!parse_number(operand, &n)) asm_error("invalid .org address");
	if (n < base) asm_error(".org address is inside the code segment");
	if (n - base < pos) asm_error(".org cannot move backwards, use .org -n to overwrite");

	return n - base;
}

static void new_block(word start, int movable) {
	/* reuse an empty block, so that stacked labels stay together */
	if (nblocks && blocks[nblocks - 1].len == 0) {
		blocks[nblocks - 1].movable = movable;
		return;
	}

	if (nblocks == blockcap) {
		blockcap = blockcap ? blockcap * 2 : 64;
		blocks = realloc(blocks, blockcap * sizeof(*blocks));
		if (!blocks) asm_error("out of memory");
	}

	blocks[nblocks++] = (struct block){ start, 0, start, movable, 1 };
}

static int moves(const struct block *b) {
	return b->movable && b->zero && b->len > 0;
}

/* give every block its final place and move the data labels with it */
static void place_blocks(word code_size, word data_size) {
	word next = 0;

	for (size_t i = 0; i < nblocks; i++)
		if (!moves(&blocks[i])) {
			blocks[i].moved = next;
			next += blocks[i].len;
		}

	for (size_t i = 0; i < nblocks; i++)
		if (moves(&blocks[i])) {
			blocks[i].moved = next;
			next += blocks[i].len;
			zero_words += blocks[i].len;
		}

	for (size_t i = 0; i < label_count; i++) {
		if (!labels[i].data) continue;

		word off = labels[i].address - code_size;
		if (off >= data_size) continue;	/* end markers stay at the end */

		for (size_t j = 0; j < nblocks; j++)
			if (off >= blocks[j].start && off - blocks[j].start < blocks[j].len) {
				labels[i].address = code_size + blocks[j].moved + (off - blocks[j].start);
				break;
			}
	}
}

void first_pass(char *source) {
	char *cursor = source;
	char *line;

	word code_pc = 0;
	word data_pc = 0;

	word code_max = 0;
	word data_max = 0;

	int in_data = 0;
	int movable = 0;
	int data_org = 0;

	while ((line = next_line(&cursor)) != NULL) {
		ParsedLine parsed;
		parse_line(line, &parsed);

		if (strcmp(parsed.mnemonic, ".org") == 0) {
			if (parsed.operand_count != 1) asm_error(".org requires one operand");

			if (in_data) {
				data_org = 1;
				data_pc = resolve_org(parsed.operands[0], data_pc, code_max);
				if (data_pc > data_max) data_max = data_pc;
			} else {
				code_pc = resolve_org(parsed.operands[0], code_pc, 0);
				if (code_pc > code_max) code_max = code_pc;
			}
		}

		if (parsed.label[0]) {
			word address;

			if (in_data) {
				dword absolute = (dword)code_pc + (dword)data_pc;
				if (absolute > (dword)(word)~(word)0)
					asm_error("data address overflow");

				address = (word)absolute;
				new_block(data_pc, movable);
			} else address = code_pc;
			add_label(parsed.label, address);
			labels[label_count - 1].data = in_data;
		}

		if (!parsed.mnemonic[0]) continue;
		if (strcmp(parsed.mnemonic, ".org") == 0) continue;

		/* directives */

		if (strcmp(parsed.mnemonic, "zeromove") == 0 || strcmp(parsed.mnemonic, "zerokeep") == 0) {
			if (parsed.operand_count != 0) asm_error("zeromove and zerokeep take no operands");
			movable = parsed.mnemonic[4] == 'm';
			if (in_data) new_block(data_pc, movable);
			continue;
		}

		if (strcmp(parsed.mnemonic, "entry") == 0) {
			if (in_data) asm_error("entry directive must be before .data");
			if (parsed.operand_count != 1) asm_error("entry requires one operand");
			if (entry_seen) asm_error("duplicate entry directive");
			if (strlen(parsed.operands[0]) >= sizeof(entry_name)) asm_error("entry operand too long");

			strcpy(entry_name, parsed.operands[0]);

			entry_seen = 1;
			continue;
		}

		if (strcmp(parsed.mnemonic, "multi") == 0) {
			multi = 1;
			continue;
		}


		if (strcmp(parsed.mnemonic, "heap") == 0) {
			if (in_data) asm_error("heap directive must be before .data");
			if (parsed.operand_count != 1) asm_error("heap requires one operand");
			if (strcmp(parsed.operands[0], "auto") == 0) {
				heap_mode = HEAP_AUTO;
				heap_size = DEFAULT_HEAP_SIZE;
			} else if (parsed.operands[0][0] == '+') {
				heap_mode = HEAP_PLUS;
				if (!parse_number(parsed.operands[0] + 1, &heap_extra)) asm_error("invalid heap size");
			} else {
				heap_mode = HEAP_FIXED;
				if (!parse_number(parsed.operands[0], &heap_size)) asm_error("invalid heap size");
			}

			continue;
		}

		if (strcmp(parsed.mnemonic, "stack") == 0) {
			if (in_data) asm_error("stack directive must be before .data");
			if (parsed.operand_count != 1) asm_error("stack requires one operand");
			if (!parse_number(parsed.operands[0], &stackptr)) asm_error("invalid stack base pointer");
			stack_seen = 1;

			continue;
		}


		/* data area */

		if (strcmp(parsed.mnemonic, ".data") == 0) {
			if (parsed.operand_count != 0) asm_error(".data takes no operands");
			if (in_data) asm_error("duplicate .data section");

			in_data = 1;
			code_pc = code_max;
			continue;
		}

		if (in_data) {
			if (strcmp(parsed.mnemonic, ".word") != 0) asm_error("only .word declarations are supported in .data");
			if (parsed.operand_count != 1) asm_error(".word requires one operand");

			struct word_operand operand;
			parse_word_operand(parsed.operands[0], &operand);
			int zero = 1;
			if (!operand.words) zero = operand.value == 0;
			else for (unsigned long i = 0; i < operand.nwords; i++)
				if (operand.words[i]) zero = 0;
			free(operand.words);

			unsigned long count = operand.count;

			if (count > (unsigned long)((word)~(word)0 - data_pc))
				asm_error("data segment is too large");

			if (!nblocks) new_block(data_pc, movable);
			blocks[nblocks - 1].len += (word)count;
			if (!zero) blocks[nblocks - 1].zero = 0;

			data_pc += (word)count;
			if (data_pc > data_max) data_max = data_pc;
			continue;
		}

		int size = instruction_size(parsed.mnemonic);

		if (size < 0) {
			fprintf(stderr, "assembler: unknown instruction: %s\n", parsed.mnemonic );
			exit(EXIT_FAILURE);
		}

		if (code_pc > (word)~(word)0 - (word)size) asm_error("code is too large");
		code_pc += (word)size;
		if (code_pc > code_max) code_max = code_pc;
	}

	if (code_max == 0) asm_error("program contains no instructions");

	/* .org fixes data positions, so nothing moves then */
	if (!data_org) place_blocks(code_max, data_max);
	else nblocks = 0;

	code_capacity = (unsigned long)code_max;
	data_capacity = (unsigned long)data_max;

	if (code_capacity > ((unsigned long)-1) / sizeof(word)) asm_error("code is too large");
	if (data_capacity > ((unsigned long)-1) / sizeof(word)) asm_error("data is too large");

	code = calloc(code_capacity, sizeof(word));
	if (!code) asm_error("out of memory");

	if (data_capacity > 0) {
		data = calloc(data_capacity, sizeof(word));
		if (!data) asm_error("out of memory");
	}

	code_count = 0;
	data_count = 0;
	code_pos = 0;
	data_pos = 0;
}

void assemble_instruction(const ParsedLine *line) {
	const struct opcode_info *info = find_opcode(line->mnemonic);

	if (!info) asm_error("unknown instruction during assembly");

	require_operands(line, (int)strlen(info->operands));
	emit_code(info->opcode);

	for (int i = 0; info->operands[i]; i++) {
		const char *text = line->operands[i];

		switch (info->operands[i]) {
			case 'l': emit_code(get_literal(text)); break;
			case 'r': emit_code(get_register(text)); break;
			case 'd': emit_code(get_dregister(text)); break;
			case 'h': emit_code(get_address(text)); break;
			default: asm_error("bad operand kind in opcodes.def");
		}
	}
}

void second_pass(char *source) {
	int in_data = 0;
	size_t block = 0;
	char *cursor = source;
	char *line;

	while ((line = next_line(&cursor)) != NULL) {
		ParsedLine parsed;

		parse_line(line, &parsed);

		if (!parsed.mnemonic[0]) continue;

		if (strcmp(parsed.mnemonic, "entry") == 0 ||
			strcmp(parsed.mnemonic, "heap") == 0 ||
			strcmp(parsed.mnemonic, "stack") == 0 ||
			strcmp(parsed.mnemonic, "multi") == 0 ||
			strcmp(parsed.mnemonic, "zeromove") == 0 ||
			strcmp(parsed.mnemonic, "zerokeep") == 0)
			continue;

		if (strcmp(parsed.mnemonic, ".data") == 0) {
			in_data = 1;
			continue;
		}

		if (strcmp(parsed.mnemonic, ".org") == 0) {
			require_operands(&parsed, 1);

			if (in_data) {
				data_pos = resolve_org(parsed.operands[0], (word)data_pos, (word)code_count);
				if (data_pos > data_count) data_count = data_pos;
			} else {
				code_pos = resolve_org(parsed.operands[0], (word)code_pos, 0);
				if (code_pos > code_count) code_count = code_pos;
			}

			continue;
		}

		if (in_data) {
			if (strcmp(parsed.mnemonic, ".word") != 0) asm_error("unexpected directive in data section");
			require_operands(&parsed, 1);

			struct word_operand operand;
			parse_word_operand(parsed.operands[0], &operand);

			/* lines arrive in their original order: find the block and follow it */
			if (nblocks) {
				static word pos = 0;
				while (block + 1 < nblocks && pos >= blocks[block].start + blocks[block].len) block++;
				data_pos = blocks[block].moved + (pos - blocks[block].start);
				pos += (word)operand.count;
			}

			for (unsigned long i = 0; i < operand.count; i++) {
				if (!operand.words) emit_data(operand.value);
				else emit_data(i < operand.nwords ? operand.words[i] : 0);
			}

			free(operand.words);

			continue;
		}

		assemble_instruction(&parsed);
	}

	if (code_count == 0) asm_error("no code was assembled");
}

void write_word(FILE *file, word value) {
	byte bytes[4];

	bytes[0] = (byte)(value >> 24);
	bytes[1] = (byte)(value >> 16);
	bytes[2] = (byte)(value >> 8);
	bytes[3] = (byte)value;

	if (fwrite(bytes, 1, 4, file) != 4) asm_error("failed to write output file");
}

void write_output(FILE *file) {
	word entry;

	if (!parse_address(entry_name, &entry)) asm_error("entry refers to an unknown label or invalid address");
	if (heap_mode != HEAP_FIXED) {
		dword need = (dword)code_count + (dword)data_count +
			(heap_mode == HEAP_PLUS ? (dword)heap_extra : HEAP_RESERVE);

		if (need > (dword)(word)~(word)0) asm_error("program is too large for the heap");
		if (heap_mode == HEAP_PLUS || need > DEFAULT_HEAP_SIZE) heap_size = (word)need;
	}
	if (heap_size == 0) asm_error("heap size cannot be zero");
	if ((dword)code_count > (dword)heap_size) asm_error("code does not fit in heap");
	if ((dword)data_count > (dword)heap_size - (dword)code_count) asm_error("data does not fit in heap");
	if ((dword)entry >= (dword)code_count) asm_error("entry address is outside the code segment");
	if (code_count > (unsigned long)~(word)0 || data_count > (unsigned long)~(word)0) asm_error("segment is too large");
	if (!stack_seen) stackptr = (word)(code_count + data_count);

	if (!file) {
		perror("<stdin>");
		exit(EXIT_FAILURE);
	}

	word header[VMHEADERWORDS] = {0};

	header[0 ] = VMMAGIC;
	header[1 ] = VMVERSION;
	header[2 ] = VMHEADERWORDS;

	header[4 ] = (word)code_count;
	header[5 ] = (word)data_count - zero_words;
	header[6 ] = entry;

	header[8 ] = heap_size;
	header[9 ] = stackptr;
	header[10] = multi;
	header[11] = zero_words;

	/* write the header */
	for (unsigned int i = 0; i < VMHEADERWORDS; i++) write_word(file, header[i]);
	for (unsigned long i = 0; i < code_count; i++) write_word(file, code[i]);
	for (unsigned long i = 0; i < data_count - zero_words; i++) write_word(file, data[i]);
}

static int label_order(const void *a, const void *b) {
	const Label *x = *(const Label *const *)a;
	const Label *y = *(const Label *const *)b;

	if (x->address != y->address) return x->address < y->address ? -1 : 1;
	if (x->data != y->data) return x->data - y->data;

	return strcmp(x->name, y->name);
}

/* symbol map thing */
void write_symbols(const char *path) {
	FILE *file = fopen(path, "w");

	if (!file) {
		perror(path);
		exit(EXIT_FAILURE);
	}

	const Label **sorted = malloc((label_count ? label_count : 1) * sizeof(*sorted));
	if (!sorted) asm_error("out of memory");

	for (size_t i = 0; i < label_count; i++) sorted[i] = &labels[i];
	qsort(sorted, label_count, sizeof(*sorted), label_order);

	fprintf(file, "# tenuis symbol map 1\n");
	fprintf(file, "# code %lu data %lu\n", (unsigned long)code_count, (unsigned long)data_count);

	for (size_t i = 0; i < label_count; i++)
		fprintf(file, "%08X %c %s\n", (unsigned int)sorted[i]->address, sorted[i]->data ? 'd' : 'c', sorted[i]->name);

	free(sorted);

	if (ferror(file) || fclose(file) != 0) {
		fprintf(stderr, "assembler: failed to write symbol map %s\n", path);
		exit(EXIT_FAILURE);
	}
}

static void usage(const char *name) {
	fprintf(stderr, "usage: %s [-s symbolmap] < source.asm > program.bin\n", name);
	exit(EXIT_FAILURE);
}

int main(int argc, char **argv) {
	const char *symbols = NULL;

	for (int i = 1; i < argc; i++) {
		if (strcmp(argv[i], "-s") == 0) {
			if (++i >= argc) usage(argv[0]);
			symbols = argv[i];
		} else if (strncmp(argv[i], "-s", 2) == 0 && argv[i][2]) {
			symbols = argv[i] + 2;
		} else usage(argv[0]);
	}

	char *raw = read_stdin();
	if (!raw) return EXIT_FAILURE;

	char *source = preprocess(raw);
	free(raw);

	unsigned long source_len = strlen(source);
	char *source_cpy = malloc(source_len + 1);

	if (!source_cpy) {
		free(source);
		fprintf(stderr, "assembler: out of memory\n");
		return EXIT_FAILURE;
	}

	memcpy(source_cpy, source, source_len + 1);

	first_pass(source);
	second_pass(source_cpy);
	write_output(stdout);
	if (symbols) write_symbols(symbols);

	word entry_address = 0;
	parse_address(entry_name, &entry_address);

	fprintf(stderr, "Assembled %zu code words and %zu data words.\n", code_count, data_count);
	fprintf(stderr, "Heap size: %u words\n", (unsigned int)heap_size);
	fprintf(stderr, "Entry point: %u\n", (unsigned int)entry_address);
	if (multi == 0) fprintf(stderr, "Processor memory locks disabled\n");
	else if (multi == 1) fprintf(stderr, "Processor memory locks enabled\n");
	if (symbols) fprintf(stderr, "Wrote %zu symbols to %s\n", label_count, symbols);

	free(code);
	free(data);

	return EXIT_SUCCESS;
}
