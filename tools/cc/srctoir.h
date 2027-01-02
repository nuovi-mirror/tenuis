#ifndef h_srctoir_
#define h_srctoir_

#include "helper.h"

#define MAXRET 8
#define MAXPARAM 16
#define MAXDIM 8		/* most dimensions in an array */
#define MAXTYPEWORDS 8		/* most words in one typedef name ("unsigned long long") */

struct Agg;
struct Sym;

typedef enum { 
	T_EOF, 
	T_IDENT, 
	T_NUM, 
	T_FLOAT,			/* a floating-point constant: num holds the bits of the double */
	T_STR, 	
	T_PUNCT, 
	T_INCLUDE 
} TokKind;

typedef struct {
	TokKind kind;
	char text[80];			/* identifier, punctuation or include name */
	unsigned long long num;
	int suf;			/* SUF_* on an integer constant */
	char *str;			/* string literal bytes */
	unsigned long slen;
	int line;
} Tok;

typedef enum { 
	B_VOID, 
	B_BOOL, 
	B_BYTE, 
	B_WORD, 
	B_DWORD,			/* 64 bits: two words */
	B_DOUBLE,			/* an IEEE 754 binary64 floating-point number: two words */
	B_INT, 
	B_NULL,
	B_AGG,			/* a struct or a union; Type.agg says which */
	B_FUNC			/* a function: only ever seen behind a pointer. word (*)(byte *) is B_FUNC with ptr 1 */
} Base;

typedef struct {
	Base base;
	int ptr;		/* levels of indirection */
	int bconst;		/* the base object is const */
	int tconst;		/* the value itself is const */
	int bvol, tvol;		/* the same two, for volatile */
	int uns;		/* unsigned: of the base type, so for a pointer it is what is pointed to */
	struct Agg *agg;	/* B_AGG: the struct or union (NULL otherwise) */
	struct Sym *fn;		/* B_FUNC: the signature (a Sym with nrets, rets, nparams, params and variadic) */
	/* a pointer into a multidimensional array points at a whole row: rank counts
	 * the row's dimensions (0 for an ordinary pointer) and dim gives their sizes */
	int rank;
	int dim[MAXDIM];
} Type;

/* a switch being compiled */
typedef struct Sw {
	struct Sw *up;
	char *dispatch, *end, *deflt;
	long long *val;
	char **lab;
	int n, cap;
} Sw;

/* one member of a struct or union */
typedef struct {
	char name[80];
	Type type;		/* the element type, for an array member */
	int offset;		/* in bytes from the start of the aggregate */
	int count;		/* array member: its element count; 0 for a plain member */
} Member;

/* a struct or union */
typedef struct Agg {
	char tag[80];		/* "" when anonymous */
	int isunion;
	int complete;		/* the body has been seen */
	int nmem, cmem;
	Member *mem;
	int size;		/* in bytes */
} Agg;


enum { 
	S_VAR, 
	S_ARR, 
	S_FUNC,
	S_TYPE,			/* a typedef name; the aliased type is in Sym.type */
	S_TAG,			/* "struct x", "union x" or "enum x"; Sym.agg is NULL for an enum */
	S_CONST			/* an enumeration constant; its value is Sym.cval */
};

typedef struct Sym {
	char name[80];
	char *ir;
	int kind;
	Type type;			/* variables: the type. arrays: the decayed pointer type */
	int global, external;
	int boxed;			/* a scalar whose address is taken: the IR variable points at its storage */
	char *size;			/* arrays: element count operand */
	int nrets, nparams, defined;
	int variadic;			/* functions: takes more arguments after the named ones ("...") */
	Type rets[MAXRET], params[MAXPARAM];
	struct Agg *agg;		/* S_TAG */
	long long cval;			/* S_CONST */
} Sym;


/* a label written in the source, for goto */
typedef struct {
	char *name;
	char *ir;			/* the IR label it stands for */
	int defined;
	int line;			/* where it was first used or defined */
} Lab;

typedef struct {
	Buf defs, body;
	int ntemp, nlabel;
	char *name;			/* the function being compiled */
	char *funcstr;			/* the string that __func__ stands for, once it has been used */
	Lab *lab;			/* the labels of the function */
	int nlab, caplab;
	int nrets;
	int variadic;			/* the function being compiled takes "..." */
	Type rets[MAXRET];
	char *brk[64], *cont[64];	/* cont is NULL for a switch that is not inside a loop */
	struct Sw *sw;			/* the innermost switch being parsed */
	int nloop;
} Fn;


typedef enum { 
	V_REG, 
	V_LIT, 
	V_MEM, 
	V_ARR, 
	V_CMP 
} VKind;

typedef struct Logic Logic;

typedef struct {
	VKind kind;
	Type type;
	char op[96];			/* IR operand. V_MEM: the address operand */
	char a[96], b[96];		/* V_CMP operands */
	const char *cmp;		/* V_CMP operator */
	int aligned;			/* pointer known to be word aligned */
	int isvar;			/* a named variable */
	int discard;			/* the "_" destination */
	Sym *sym;
	long long lit;
	int wide;			/* a constant that does not fit in a word */
	int big;			/* an integer constant from 2^63 up: lit holds it less 2^64 */
	int fcmp;			/* V_CMP: the operands are doubles, so its opposite is not the other tests */
	long long acount;		/* an array member: its element count (the value is the decayed pointer) */
	Logic *logic;			/* how an && or || was built, so branch() can redo it */
	int negated;			/* an odd number of '!' applied to it */
} Val;

typedef struct {
	int ndim, dim[MAXDIM];
	int bytes;		/* the elements are bytes, so a row can be a string */
	int dry;		/* only measure: emit nothing */
	long long high;		/* one past the last element given */
	Val flat;		/* the whole array as a pointer to its elements */
	const char *name;
} Minit;

/* an && or || has already been written out as a Boolean. If it turns out that
 * it only feeds a jump, that code is cut off again and replaced by jumps */
struct Logic {
	int isor;
	Val l, r;
	char *rcode;			/* code that must run before r is tested */
	char *text;			/* the Boolean form, to check it is still last */
	unsigned long from;		/* where that form starts in the body */
};

typedef struct {
	char *ir;		/* the array */
	Type pt;		/* its pointer type */
	int unit;		/* bytes in one element: 1 or 4 */
	char *words;		/* a byte array seen as a Word Pointer, made on first use */
	unsigned long pend;	/* literal bytes of the current word that are not in memory yet */
	int bytewise;		/* the current word is in memory; its other bytes go in one at a time */
} Arr;

const char *puncts3[] = { "<<=", ">>=", "...", NULL };
const char *puncts2[] = {
	"<<", ">>", "<=", ">=", "==", "!=", "&&", "||", "++", "--", "->",
	"+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", NULL
};

const char *reserved[] = {
	"word", "dword", "double", "byte", "bool", "void", "const", "volatile", "signed", "unsigned", "if", "else", "while", "for", "do",
	"break", "continue", "return", "true", "false", "null", "sizeof", "typedef",
	"struct", "union", "enum", "switch", "case", "default", "goto", "__func__", NULL
};

Sym **syms;
int nsyms, symcap;
int scopes[128], nscopes;

char **used;
int nused, usedcap, nglobal_used;

int tagged_type;		/* the type parse_base just read was a struct, union or enum specifier */

Fn *F;
Fn initfn;
Buf gdefs, funcs;
int nstr;

const struct { const char *op; int prec; } tab[] = {
	{"||", 1}, {"&&", 2}, {"|", 3}, {"^", 4}, {"&", 5}, {"==", 6}, {"!=", 6},
	{"<", 7}, {"<=", 7}, {">", 7}, {">=", 7}, {"<<", 8}, {">>", 8},
	{"+", 9}, {"-", 9}, {"*", 10}, {"/", 10}, {"%", 10}, {NULL, 0}
};

char **included;
int nincluded;
char **incdirs;
int nincdirs;
int ntoks, tp;
Tok *toks;

void parse_top (void);
Sym *lookup (const char *name);
Val parse_expr (void);
Val parse_full (void);
Val parse_ternary (void);
Val parse_unary (void);
Val parse_binary (int minprec);
Type parse_type_full (void);
void parse_base (Type *t);
void parse_stars (Type *t);
Val parse_member (Val base, const char *name, int arrow);
void agg_copy (Val dst, Val src);
void store_lvalue (Val lhs, Val rhs);
void compound_assign (Val lhs, const char *op, Val rhs);
void loop_push (char *brk, char *cont);
void parse_stmt (void);
Val do_cast (Val v, Type to);
void parse_cond (void (*)(Val));
long long const_binary (int n);
long long const_expr (void);
void parse_global_var (Type base, Type first, char *name);
int is_fnptr (Type t);
char *type_list (Type *v, int n);
char *param_list (Sym *f);
Type fnptr_of (Sym *f);
Val func_addr_val (Sym *f);
Val parse_ptr_call (Val fp);
void parse_fnptr_decl (Type *t, char **name, int named);
Type parse_type_name (char **name);
char *parse_declarator (Type *t);
void branch_plain (Val v, int on_true, const char *label);

#endif
