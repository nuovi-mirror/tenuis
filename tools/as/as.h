#ifndef h_as_
#define h_as_

#include "vm.h"

#define MAX_LINE 16384
#define MAX_LABELS 16386
#define MAX_LABEL_LEN 256
#define MAX_OPERANDS 10
#define MAX_OPERAND_LEN 1024
#define MAX_DEFINES 4096
#define MAX_MACROS 1024
#define MAX_PARAMS 16
#define MAX_MACRO_DEPTH 16
#define MAX_MACRO_EXPANSIONS 1000000

#define DEFAULT_HEAP_SIZE (1024u * 1024u)
#define HEAP_RESERVE 262144

/*
extern const struct opcode_info opcode_table[];
extern unsigned long opcode_count;
*/

/* heap-related */
static struct block *blocks;
static size_t nblocks, blockcap;
static word zero_words;

enum { HEAP_AUTO, HEAP_FIXED, HEAP_PLUS };
static int heap_mode = HEAP_AUTO;
static word heap_extra;

struct opcode_info {
	const char *name;
	word opcode;
	const char *operands;
};

struct block { 
	word start;
	word len;
	word moved; 
	int movable;
	int zero; 
};

typedef struct {
	char name[MAX_LABEL_LEN];
	word address;
	int data;		/* 1 when defined in the .data section */
} Label;

typedef struct {
	char label[MAX_LABEL_LEN];
	char mnemonic[32];
	char operands[MAX_OPERANDS][MAX_OPERAND_LEN];
	int operand_count;
} ParsedLine;

struct word_operand {
	unsigned long count;	/* words produced, padding included */
	word value;		/* the repeated word, when words is NULL */
	word *words;		/* packed string words, when not NULL */
	unsigned long nwords;	/* how many of count the string fills */
};

struct define {
	char name[MAX_LABEL_LEN];
	char *value;
};

struct macro {
	char name[MAX_LABEL_LEN];
	int nparams;
	char params[MAX_PARAMS][MAX_LABEL_LEN];
	int nlines;
	char **lines;
};

struct sbuf {
	char *data;
	unsigned long len;
	unsigned long cap;
};

extern struct define defines[MAX_DEFINES];
extern unsigned long define_count;

extern struct macro macros[MAX_MACROS];
extern unsigned long macro_count;

extern unsigned long macro_expansions;
extern unsigned long macro_unique;

extern Label labels[MAX_LABELS];
extern size_t label_count;

extern word *code;
extern size_t code_count;
extern size_t code_capacity;

extern word *data;
extern size_t data_count;
extern size_t data_capacity;

extern word heap_size;
extern word stackptr;
extern int stack_seen;

extern char entry_name[128];
extern int entry_seen;

extern unsigned int multi;

/* parser.c */
int parse_number(const char *text, word *value);
long parse_string_bytes(const char *text, byte *out);
int parse_string32(const char *text, word *value);
int parse_register(const char *text, word *reg);
int parse_dregister(const char *text, word *reg);
int parse_literal(const char *text, word *value);
int parse_address(const char *text, word *address);
void parse_line(char *line, ParsedLine *out);
int hex_value(char c);
int find_label(const char *name, word *address);
void add_label(const char *name, word address);
word get_literal(const char *text);
word get_register(const char *text);
word get_dregister(const char *text);
word get_address(const char *text);
void require_operands (const ParsedLine *line, int expected);

/* helper.c */
void asm_error(const char *message);
char *trim(char *s);
int is_identifier_start(char c);
int is_identifier_char(char c);
int valid_identifier(const char *s);
void strip_comment(char *line);
void emit_code(word value);
void emit_data(word value);

/* as.c */
void expand_line(const char *s, int depth, struct sbuf *out);
int instruction_size(const char *mnemonic);
void assemble_instruction(const ParsedLine *line);	
void first_pass(char *src);
void second_pass(char *src);
void write_output(FILE *file);
void write_symbols(const char *path);

#endif
