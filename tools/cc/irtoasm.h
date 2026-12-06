#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "helper.h"

#define AS_MAX_LABELS 16386	/* MAX_LABELS in tools/as/as.h */
#define MAXARGS 32		/* more than the front end allows */

enum { T_WORD, T_BYTE, T_BOOL, T_BPTR, T_WPTR };

enum { ADD, SUB, MUL, DIV, MOD, AND, OR, XOR, SHL, SHR };

static const struct { const char *base; int comm; } alu[] = {
	{ "add", 1 }, { "sub", 0 }, { "mul", 1 }, { "div", 0 }, { "mod", 0 },
	{ "and", 1 }, { "or", 1 }, { "xor", 1 }, { "lshift", 0 }, { "rshift", 0 },
};

#define REG_FIRST 5
#define REG_LAST 62

typedef struct Sym {
	char *name;
	char *label;
	int type;
	int reg;		/* the register it lives in, or -1 for a word of memory */
	int used;		/* anything in the function ever mentions it */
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
} Fn;

typedef struct Opnd {
	int lit;		/* a literal rather than a variable */
	const char *text;	/* the literal, as assembler text */
	Sym *sym;
} Opnd;

typedef struct Toks {
	char **v;
	int n, cap;
} Toks;

typedef struct Hdr {
	char *name;
	int nrets, nparams;
	int variadic;		/* the parameter list ends in "..." */
	int *ptype;
	char **pname;
} Hdr;

static Buf code, data;			/* the output, as text */
static unsigned long ncode, ndata;	/* and its size in words */

static char **lines;
static int nlines;

static char **used;			/* every label handed out */
static int nused, cused;

static SymTab gtab, ltab;		/* global and current function symbols */
static Fn **fns;
static int nfns;

static Fn *cur;				/* function being compiled */
static char *cur_ra;			/* its return address slot, if that is not in a register */
static int cur_ra_reg;			/* ... or the register it is in (else -1) */
static int regalloc = 1;		/* keep variables in registers (-n turns it off) */
static char *cur_fb;			/* its saved stack pointer slot, or NULL */
static Sym *cur_vb, *cur_vn;		/* variadic function: where its extra arguments start, and how many */
static char **jname, **jlabel;		/* its IR labels */
static int njl, cjl;
static unsigned nret, narr, nstr, nrv;

static char *entry;
static int report;
