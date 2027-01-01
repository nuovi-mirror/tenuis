#ifndef h_irtoasm_
#define h_irtoasm_

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "helper.h"

#define FPSIGN 0x8000000000000000ULL

#define AS_MAX_LABELS 16386	/* MAX_LABELS in tools/as/as.h */
#define MAXARGS 32		/* more than the front end allows */
#define RA_WEIGHT 3		/* the return address: popped once, jumped to once */
#define MAXCONSTS 12

#define REG_FIRST 7
#define REG_LAST 53		/* 54 - 63 reserved */
#define DREG_FIRST 4		/* d0 - d3 are scratch, like r1 - r4 */
#define DREG_LAST 15


#define BIT(set, k) ((set)[(k) >> 3] >> ((k) & 7) & 1)
#define SETBIT(set, k) ((set)[(k) >> 3] |= (unsigned char)(1 << ((k) & 7)))

enum { T_WORD, T_BYTE, T_BOOL, T_BPTR, T_WPTR, T_DWORD, T_DPTR, T_DOUBLE };
enum { ADD, SUB, MUL, DIV, MOD, AND, OR, XOR, SHL, SHR, SAR };
enum { M_WORD, M_DWORD, M_ANY, M_DOUBLE, M_64 };

const struct { const char *base; int comm; } alu[] = {
	{ "add", 1 }, { "sub", 0 }, { "mul", 1 }, { "div", 0 }, { "mod", 0 },
	{ "and", 1 }, { "or", 1 }, { "xor", 1 }, { "lshift", 0 }, { "rshift", 0 },
	{ "arshift", 0 },
};

/* the same operations on double words, in the same order */
const char *const dwname[] = {
	"dwadd", "dwsub", "dwmul", "dwdiv", "dwmod", "dwand", "dwor", "dwxor",
	"dwlshift", "dwrshift", "dwarshift",
};

/* the operations a Double has, in the same order; NULL: there is none (it is not
   an integer, so no bit operations or shifts) */
const char *const fpname[] = {
	"fpdwadd", "fpdwsub", "fpdwmul", "fpdwdiv", "fpdwmod", NULL, NULL, NULL, NULL, NULL, NULL,
};

typedef struct Sym {
	char *name;
	char *label;
	int type;
	int reg;		/* the register it lives in, or -1 for a word of memory */
	int used;		/* anything in the function ever mentions it */
	int uns;		/* declared Unsigned: it is divided and compared with the unsigned opcodes */
} Sym;

typedef struct SymTab {
	Sym **v;
	int n, cap;
} SymTab;

typedef struct Fn {
	char *name;
	char *label;
	int id;
	int defined;
	int nrets;
	int refline;		/* first line that calls it */
	int dyn;		/* has an Allocate with a runtime size */
	int anyalloc;		/* has any Allocate */
	int rec;		/* can reach itself through calls */
	int usefb;		/* needs to reset the stack when it returns */
	struct Fn **calls;
	int ncalls, ccalls;
	int external;
	int hasbody;
	int first, last;	/* its lines of IR: Function (or Initialize) ... Finish */
	char **lname;		/* its locals, parameters included, ... */
	long *lw;		/* ... how much each is used (loops count for more) ... */
	int *lreg;		/* ... and the register each was given, or -1 */
	int nl;
	int ra_reg;		/* the register its return address lives in, or -1 */
	unsigned long long mask;	/* every register it uses */
	long wtotal;
	int planned;
	char **kname;		/* literals kept in registers: the text, ... */
	long *kw;			/* ... how much each is used, ... */
	int *kreg;		/* ... and the register */
	int nk;
	int ncl;			/* the calls in it, and which locals are live after each */
	int *clline;
	unsigned char **cllive;
	int *ldw;		/* which locals are DWords: they get d registers, not r */
	unsigned dmask;		/* every d register it uses */
	int have_sig;		/* the types below are known */
	int nptypes, *ptype;	/* parameter types (T_*) */
	int nrtypes, *rtype;	/* return types (nrets counts words) */
} Fn;

typedef struct Opnd {
	int lit;		/* a literal rather than a variable */
	const char *text;	/* the literal, as assembler text */
	Sym *sym;
	unsigned long long dv;	/* a numeric literal as 64 bits */
	int wide;		/* ... that does not fit in a word */
	int isd;		/* 64 bits: a DWord or a Double, a variable or a literal in such a place */
	int isf;		/* ... and it is a Double (isd is set too) */
	int isw;		/* a word used as a DWord shift count */
} Opnd;

typedef struct Indexed {
	const char *tmp;
	Opnd base, index;
	const char *how;	/* "add" or "mul" if index is still to be combined */
	Opnd k;			/* with this */
} Indexed;

typedef struct Toks {
	char **v;
	int n, cap;
} Toks;

typedef struct Sum { 
	char *tmp;
	char *a;
	char *k; 
	const char *how; 
} Sum;

typedef struct Hdr {
	char *name;
	int nrets, nparams;
	int variadic;		/* the parameter list ends in "..." */
	int *ptype;
	int *puns;		/* the parameters that were declared Unsigned */
	char **pname;
	int *rtype;		/* return types, nrets of them */
	int nrw, npw;		/* words returned, words of named parameters */
} Hdr;

Buf code, data;			/* the output, as text */
unsigned long ncode, ndata;	/* and its size in words */

char **gconst, **garr;
int ngconst, ngarr;

char **lines;
int nlines;

char **used;			/* every label handed out */
int nused, cused;

SymTab gtab, ltab;		/* global and current function symbols */
Fn **fns;
int nfns;

Sum *sumv;
int nsum, csum;

char *lvol, **vnames;
int nvnames;

char **vlabels;
int nvlabels, vline;

Indexed *ixv;
int nix, cix;


/* a call through a pointer could reach any function whose address is taken. So that the call graph says so, such a call is
   a call to this stand-in, and the stand-in calls every function whose address is taken */
Fn *indirect;
Fn **taken;
int ntaken;

Fn *cur;			/* function being compiled */
char *cur_ra;			/* its return address slot, if that is not in a register */
int cur_ra_reg;			/* ... or the register it is in (else -1) */
int regalloc = 1;		/* keep variables in registers (-n turns it off) */
char *cur_fb;			/* its saved stack pointer slot, or NULL */
Sym *cur_vb, *cur_vn;		/* variadic function: where its extra arguments start, and how many */
char **jname, **jlabel;		/* its IR labels */
int njl, cjl;
unsigned nret, narr, nstr, nrv;

char *entry;
int report;

int is64 (int type);
void forget_indexed (void);
void forget_sums (void);
Indexed *find_indexed (const char *tmp);
int can_index (const char *tmp);
int keeps_values (const char *op);
void index_parts (Indexed *x, int *rb, int *ri, char *k, size_t size);
void index_ins (Indexed *x, const char *kind, const char *regs, int a, int b, int c, const char *k);

#endif
