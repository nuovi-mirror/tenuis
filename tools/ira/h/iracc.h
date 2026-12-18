#ifndef __iracc_h_
#define __iracc_h_

#define SRCSIZE 65536
#define MAXMODS 32

/* stdpath, where import "std/..." is found; written by the Makefile */
#include "stdpath.h"

enum { T_EOF, T_ID, T_NUM, T_STR, T_OP, T_FLT };
enum { Y_INT, Y_WPTR, Y_BPTR, Y_NULL, Y_FLT, Y_DPTR };	/* types of values; Y_FLT is an IR Double, Y_DPTR a DWord Pointer */
enum { K_REG, K_MEM, K_ARR };		/* variable: IR variable, memory cell, array */
enum { L_REG, L_MEM };			/* assignment target: variable or address */

struct sym { byte name[32]; word id; byte type; byte kind; };
struct fun { byte name[32]; word nparams; bool ret; byte rtype; byte ptypes[8]; };
struct sym syms[256];
struct fun funs[256];

/* one source file: its text is src[start..end). mods[0] is the prelude
 * and mods[1] is the program read from standard input */
struct mod { byte name[64]; word start; word end; bool done; };
struct mod mods[MAXMODS];
word order[MAXMODS];		/* compile order: imports come first */
word nmods, norder, cur, used;

word tk;			/* current token */
word nsyms, nfuns, nvars, nlabels;
word len, pos, line = 1;
word rettype;			/* ... and of which type */
word lvk, lvv, lvt;		/* assignment target: kind, variable, type */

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
void declare(byte *name, word id, word type, word kind);
bool addrtaken(byte *name);
word coerce(word e, word t);
word number(byte *s);
struct fun *findfun(byte *name);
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
void function(bool ext);
word addmod(byte *name);
void readmod(word m);
void rewindmod(word m);
void loadmod(word m);

#endif
