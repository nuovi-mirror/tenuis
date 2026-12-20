#ifndef disas_h_
#define disas_h_

#include "vm.h"

#define OPLIMIT 0x400
#define MAXNAME 256

struct opinfo {
	const char *name;
	word opcode;
	const char *operands;
};

const struct opinfo optable[] = {
#define OPCODE(name, value, handler, operands) { #name, value, operands },
#include "opcodes.def"
#undef OPCODE
};

const struct opinfo *byopcode[OPLIMIT];

struct sym {
	word addr;
	int data;		/* 1 for a data label, 0 for a code label */
	int placed;		/* 1 when a label line is written for it */
	char *name;
};

struct sym *syms;
size_t nsyms;
size_t capsyms;

word *words;		/* the whole program, header included */
word *code;
word *data;
word code_count;
word data_count;
unsigned char *kind;	/* per code word: 0 inside an instruction, 1 start, 2 not an instruction */

int opt_labels;		/* -l: name jump targets that have no symbol */
int opt_listing;		/* -a: show addresses and raw words */
const char *prog = "disas";

void die (const char *format, ...);
void *xalloc (size_t n);
word rd32 (const unsigned char *p);
int target_index (const struct opinfo *op);
int sym_rank (const struct sym *s);
int sym_cmp (const void *a, const void *b);
void add_sym (word addr, int isdata, const char *name);
void load_map (const char *path);
size_t first_at (word addr);
const struct sym *find_sym (word addr, int prefer_data);
const struct sym *near_sym (word addr, int isdata);
void fmt_literal (word v, char *out, size_t n);
void fmt_text (word v, char *out, size_t n);
void print_labels (FILE *out, word addr, int isdata);
int has_labels (word addr, int isdata);
void read_program (const char *path);
void scan_code (void);
void add_target_labels (word entry);
void place_symbols (void);
void print_header (FILE *out, const char *path, word entry);
void print_instruction (FILE *out, word pc);
void print_code (FILE *out);
void print_data (FILE *out);
void usage (void);

#endif
