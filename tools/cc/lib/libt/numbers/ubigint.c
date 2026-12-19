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

unsigned word __ubmul1 (unsigned word *r, unsigned word *a, unsigned word m, word n) {
	unsigned dword c = 0;
	word i;

	for (i = 0; i < n; i++) {
		c += (unsigned dword)a[i] * (unsigned dword)m;
		r[i] = (unsigned word)c;
		c >>= 32;
	}

	return((unsigned word)c);		/* carry out: the high word */
}

word __ubcmp (unsigned word *a, unsigned word *b, word n) {
	word i;

	for (i = n - 1; i >= 0; i--) {
		if (a[i] > b[i]) return(1);
		if (a[i] < b[i]) return(-1);
	}

	return(0);
}

void __ubshl (unsigned word *a, word bits, word n) {
	word ws = bits / 32;
	word bs = bits % 32;
	word i;

	if (ws > 0) {
		for (i = n - 1; i >= 0; i--) {
			if (i >= ws) a[i] = a[i - ws];
			else a[i] = 0;
		}
	}

	if (bs > 0) {
		for (i = n - 1; i > 0; i--) a[i] = (a[i] << bs) | (a[i - 1] >> (32 - bs));
		a[0] = a[0] << bs;
	}
}
