#ifndef __libt_h_numbers_
#define __libt_h_numbers_

typedef struct uint128 {
	unsigned word w[4]; /* 0 lsw */
} uint128;

bool, word wordtostr (byte *buff, word buffsize, word n);
bool, word strtoword (const byte *ptr);
bool, word doubletostr (byte *o, word n, double v, word precision);

unsigned word __ubadd (unsigned word *r, unsigned word *a, unsigned word *b, word n);
unsigned word __ubsub (unsigned word *r, unsigned word *a, unsigned word *b, word n);
unsigned word __ubmul1 (unsigned word *r, unsigned word *a, unsigned word m, word n);
word __ubcmp (unsigned word *a, unsigned word *b, word n);
void __ubshl (unsigned word *a, word bits, word n);

unsigned word uadd128 (uint128 *r, uint128 *a, uint128 *b);
unsigned word usub128 (uint128 *r, uint128 *a, uint128 *b);

#include <numbers/strtoword.c>
#include <numbers/wordtostr.c>
#include <numbers/doubletostr.c>

#include <numbers/ubigint.c>

#include <numbers/uint128.c>

#endif
