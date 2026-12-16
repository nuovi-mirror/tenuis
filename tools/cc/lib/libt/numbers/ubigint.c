#include <libt/numbers.h>

unsigned word __ubadd (unsigned word *r, unsigned word *a, unsigned word *b, word n) {
	unsigned dword c = 0;
	word i;

	for (i = 0; i < n; i++) {
		c += (unsigned dword)a[i] + (unsigned dword)b[i];
		r[i] = (unsigned word)c;
		c >>= 32;
	}

	return((unsigned word)c);		/* carry: 0 or 1 */
}

unsigned word __ubsub (unsigned word *r, unsigned word *a, unsigned word *b, word n) {
	unsigned dword t;
	unsigned word borrow = 0;
	word i;

	for (i = 0; i < n; i++) {
		t = (unsigned dword)a[i] - (unsigned dword)b[i] - (unsigned dword)borrow;
		r[i] = (unsigned word)t;
		borrow = (unsigned word)(t >> 63); /* 1 if it wraps */
	}

	return(borrow);
}
