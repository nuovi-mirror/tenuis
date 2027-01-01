#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "helper.h"

#define MAXARGS		10
#define MAXP		32		/* parameters of an inlined function */
#define MAXRET		16		/* values it returns */
#define MAX_LABEL_LEN	64		/* the assembler's limits */
#define MAX_LABELS	16386
#define MAXLAB 8

#define MAPINT(i) ((void *)(intptr_t)(i))
#define INTMAP(p) ((int)(intptr_t)(p))
#define NO(msg) do { f->ok = 0; f->why = msg; free(mark); return msg; } while (0)
#define MARK(x) do { int x_ = (x); if (!live[x_]) { live[x_] = 1; wl[nwl++] = x_; } } while (0)

typedef struct Ent { 
	char *key; 
	void *val; 
} Ent;

typedef struct XForm { 
	const char *op; 
	int base, index, data; 
} XForm;

typedef struct Map { 
	Ent *e; 
	unsigned cap, 
n; } Map;

typedef struct Ln {
	int kind;
	char *raw;		/* what is printed, no newline */
	char *label;		/* K_LABEL, and K_DATA when it defines one */
	char *op;		/* lower case; K_INSN, K_DIR, K_DATA */
	char *arg[MAXARGS];
	int nargs;
	char *cmt;		/* trailing comment, from the ';' */
	int dead;
	int vol;		/* "volatile": no pass may match, move or drop it */
} Ln;

typedef struct LnVec { 
	Ln **v; 
	int n;
	int cap; 
} LnVec;

typedef struct Opnd { 
	char kind; 
	char *text; 
} Opnd;	/* 'l' literal, 'h' memory, 'r' register */

typedef struct Site {
	int first, jmp, popr;
	int nargs;
	Opnd arg[MAXP];
	char *callee, *ret, *cnt;
	int lab[MAXLAB], nlab;		/* label lines between the jmpl and the popr */
} Site;

typedef struct Lex {
	char *label;
	char *op;
	char *arg[MAXARGS];
	char *cmt;
	int nargs;
	int vol;
} Lex;

typedef struct Ret {
	int start, end;		/* first value push (or the count push) .. the jmpr */
	int cnt, load;		/* the count push, the return address load (or -1) */
	int n;
	Opnd v[MAXRET];		/* v[k] is the k-th value returned */
} Ret;

typedef struct Func {
	int ok;
	const char *why;
	int body;		/* first line after the prologue */
	int nparams;
	Opnd param[MAXP];
	char ra_kind;
	char *ra;
	char *cnt;		/* register the prologue pops the argument count into */
	Ret *ret;
	int nret, nvals;
	int size;
} Func;

typedef struct Unit {
	char *name;		/* label it starts at, NULL for the head */
	LnVec L;
	int live, recursive, analyzed, gone;
	Func f;
} Unit;

typedef struct Stats { 
	int inlined;
	int removed_units;
	int removed_insns;
	int removed_data;
	int dropped_labels; 
} Stats;

typedef struct Block { 
	int start;
	int end; 
} Block;	/* data lines [start, end) */

enum { 
	K_TEXT, 
	K_LABEL, 
	K_INSN, 
	K_DIR, 
	K_DATA 
};

static const XForm xforms[] = {
	{ "loadxrrr", 0, 1, 2 }, { "storexrrr", 1, 2, 0 },
	{ "bloadxrrr", 0, 1, 2 }, { "bstorexrrr", 1, 2, 0 },
	{ "dwloadxrrd", 0, 1, 2 }, { "dwstorexdrr", 1, 2, 0 },
};

int inline_n = 0;
int do_dce = 1;
int verbose = 0;
int nunits;
int **adj;
int *nadj;
int *tidx;
int *tlow;
int *ton;
int *tstk; 
int tsp;
int tcount;
int *order;
int norder;
int inl_ctr;

LnVec code, data;	/* the two sections */

Stats st;

Unit *units;

Map codelabels;		/* every label defined in code */
Map unit_of;		/* boundary label -> unit index */
Map allnames;
Map gen_labels;
Map ncalls;
Map nmentions;

_Noreturn void die (const char *fmt, ...);
int streq (const char *a, const char *b);
char *trim (char *s);
int valid_ident (const char *s);
int isreg (const char *s);
int reg_eq (const char *a, const char *b);
int numval (const char *s, long *v);
unsigned hash (const char *s);
void *map_get (Map *m, const char *k);
void map_put (Map *m, const char *k, void *v);
void lv_add (LnVec *a, Ln *l);
Ln *new_ln (int kind, char *raw);
void regen (Ln *l);
Ln *mk_insn (const char *op, const char *a0, const char *a1, const char *a2);
Ln *mk_label (const char *name);
Ln *clone_insn (Ln *s, Map *ren);
int lex (char *s, Lex *x);
int is_directive (const char *op);
void set_args (Ln *l, Lex *x);
void parse_line (char *text, int *in_data);
int is (Ln *l, const char *op, int nargs);
int prev_ins (Ln **l, int i);
int next_ins (Ln **l, int n, int i);
int push_opnd (Ln *l, Opnd *o);
int pop_opnd (Ln *l, Opnd *o);
int same_loc (Opnd *a, Opnd *b);
int moves_ok (Opnd *src, Opnd *dst, int n);
void emit_moves (LnVec *out, Opnd *src, Opnd *dst, int n);
int match_call (Ln **l, int n, int jmp, Site *s, int full);
int get_consumers (Ln **l, int n, Site *s, int nvals, Opnd *dst, int *discard);
int count_insns (Unit *u);
void split_units (void);
const char *analyze (Unit *u);
void add_edge (int from, int to);
void tarjan (int v);
void build_graph (void);
int is_final (Unit *g, Ret *r);
int do_inline (Unit *u, Site *s, Unit *g, int *resume);
void inline_into (Unit *u);
void count_mentions (Map *m);
int ends_in_jump (Unit *u);
void dce (void);
void drop_orphans (Map *orig);
void rotate_loops (void);
int adj_insn (LnVec *v, int i, int dir);
void set_insn (Ln *l, const char *op, char **args, int nargs);
void fuse_calls (LnVec *v);
int save_reg (Ln *l, const char *op);
void fuse_saves (LnVec *v);
void fuse_stack_ops (void);
int count_labels (void);
void usage (void);
char *optimize (const char *input, int n, int *nlabels);
int main (int argc, char **argv);
