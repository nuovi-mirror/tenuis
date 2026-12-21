#ifndef __iracc_h_
#define __iracc_h_

#define SRCSIZE 65536
#define MAXMODS 32
#define MAXIMPS 128
#define MAXFUNS 512
#define NOMOD 255

/* stdpath, where import "std/..." is found; written by the Makefile */
#include "stdpath.h"

enum { T_EOF, T_ID, T_NUM, T_STR, T_OP, T_FLT };
enum { Y_INT, Y_WPTR, Y_BPTR, Y_NULL, Y_FLT, Y_DPTR };	/* types of values; Y_FLT is an IR Double, Y_DPTR a DWord Pointer */
enum { K_REG, K_MEM, K_ARR, K_AGG };	/* variable: IR variable, memory cell, array, struct or union */
enum { L_REG, L_MEM, L_AGG };		/* assignment target: variable, address or whole struct */
enum { F_VAL, F_ARR, F_AGG, F_AARR };	/* field: a number or pointer, an array of them, a struct, an array of structs */

#define MAXAGG 64
#define MAXFIELDS 512
#define MAXCONSTS 256
#define MAXENUMS 32
#define NOAGG 255
#define Y_AGG 8
#define Y_SPTR (Y_AGG + MAXAGG)

struct sym { byte name[32]; word id; byte type; byte kind; };
/* A function belongs to the module (file) that declares it. cname is the
 * name the IR knows it by, after "ira_". priv functions can only be used
 * in their own module. fwd is a function that is declared but not yet defined. */
struct fun { byte name[32]; byte cname[64]; word mod; word nparams; bool ret; byte rtype; byte ptypes[8]; bool priv; bool fwd; bool ext; };
struct sym syms[256];
struct fun funs[MAXFUNS];

/* a struct or union; size is in bytes and a multiple of 4, every field starts on a word */
struct agg { byte name[32]; word size; word first; word nfields; word mod; bool priv; bool isunion; bool done; };
/* type is the type of a number or pointer field, or the element pointer
 * (Y_WPTR, Y_BPTR, Y_DPTR) of an array, or Y_AGG/Y_SPTR + id for a struct and an array of them */
struct field { byte name[32]; word offset; word count; byte type; byte kind; };
struct econst { byte name[32]; word value; word mod; bool priv; };
struct ename { byte name[32]; word mod; bool priv; };
struct agg aggs[MAXAGG];
struct field fields[MAXFIELDS];
struct econst consts[MAXCONSTS];
struct ename enames[MAXENUMS];
word naggs, nfields, nconsts, nenums;

/* one source file: its text is src[start..end). mods[0] is the prelude
 * and mods[1] is the program read from standard input */
struct mod { byte name[64]; byte modname[32]; byte prefix[32]; word start; word end; bool done; };
struct mod mods[MAXMODS];
/* import alias "path": module imp.owner calls module imp.mod by the name alias */
struct imp { byte alias[32]; word owner; word mod; };
struct imp imps[MAXIMPS];
word nimps;
bool defpriv;			/* are declarations private unless marked public? */

/* a name that may be written module.name: see peekname */
word qmod;
bool qdot;
byte qname[32];
word order[MAXMODS];		/* compile order: imports come first */
word nmods, norder, cur, used;

word tk;			/* current token */
word nsyms, nfuns, nvars, nlabels;
word len, pos, line = 1;
word rettype;			/* ... and of which type */
word lvk, lvv, lvt;		/* assignment target: kind, variable, type */
word lve;			/* ... and the type of the value stored there, for L_MEM */
word plt;			/* postfix: the type of the value at the address it returned */
bool plplace;			/* postfix: did it return an address (true) or a value? */
bool aggok;			/* may a struct variable stand alone in this expression? */

byte vt[32768];			/* the type of each IR variable */
byte text[256];
byte src[SRCSIZE];

/* code prepended to the source */
const byte prelude[] = "";
/*
"extern func print(s *byte)\n\
extern func println(s *byte)\n\
extern func printint(n int)\n";
*/

bool hasret;			/* does the current function return a value? */
bool semi;			/* would a newline here end the statement? */

void out(byte *s);
void num(word n);
void fail(byte *msg);
bool is(byte *s);
bool same(byte *a, byte *b);
byte at(word i);
byte nextch(void);
bool alpha(byte c);
bool digit(byte c);
void put(word *n);
void next(void);
bool accept(byte *s);
void expect(byte *s);
byte *irname(word t);
bool isptr(word t);
word elemtype(word p);
bool isagg(word t);
bool issptr(word t);
word scaled(word p, word i);
void hex32(word w);
void fltlit(byte *s);
void fzero(word v);
word convert(word a, word to);
word mkvar(word t);
void var(word v);
word newvar(word t);
word bytevar(void);
word newlabel(void);
void label(word l);
void jump(word l);
void jumpif(word l, word a, byte *cmp, word b);
void jumpzero(word l, word a, byte *cmp);
void set(word d, word n);
void move(word d, word s);
word lookup(byte *name);
word findsym(byte *name);
word findalias(byte *name);
void peekname(void);
void eatname(void);
word findaggin(word m, byte *name);
bool isenumin(word m, byte *name);
void needpublic(word m, bool priv);
word aggname(void);
bool enumname(void);
word findconstin(word m, byte *name);
struct fun *findfunin(word m, byte *name);
struct fun *funin(word m, byte *name);
struct fun *findfun(byte *name);
void declfun(struct fun *f, byte *name);
void decl(void);
void skipimport(void);
void defaultname(word m);
bool isident(byte *n);
void setprefix(word m);
void addimp(word m, byte *alias, word k);
word findfield(word sid, byte *name);
bool namedtype(void);
word constnum(void);
word retag(word a, word t);
word loadt(word a, word t);
word fieldaddr(word a, word fi);
word postfix(word a, bool place);
word allocwords(word n);
void copyagg(word d, word s);
void addfield(word sid, byte *name, word kind, word type, word count, word size);
void aggdecl(bool isunion, bool priv);
void enumdecl(bool priv);
void declare(byte *name, word id, word type, word kind);
bool addrtaken(byte *name);
word coerce(word e, word t);
word number(byte *s);
word expr(word minprec);
word index(word a);
word load(word a);
void store(word a, word v);
word rvalue(word s);
word call(struct fun *f, bool wanted);
word addrof(void);
word atom(void);
word primary(void);
word prec(void);
void binop(byte *op, word a, word b, word d);
void arith(byte *op, word a, word b, word d);
void compare(word d, word l, byte *op, word a, word b);
void block(word brk, word cont);
void define(byte *name, word t, word e, bool init);
word ptype(void);
void zero(word a, word n);
void target(void);
void simple(void);
bool assigns(void);
void forstmt(void);
void statement(word brk, word cont);
void function(bool ext, bool priv);
word addmod(byte *name);
void readmod(word m);
void rewindmod(word m);
void loadmod(word m);

#endif
