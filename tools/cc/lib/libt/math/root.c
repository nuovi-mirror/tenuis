#include <libt/math.h>

double fproot (double x, double n) {
	if (x != x || n != n || n == 0.0 || n - n != 0.0) return(NAN);

	bool neg = false;
	if (x < 0.0) {
		/* real roots of negatives; odd n only */
		if (n < -2147483647.0 || n > 2147483647.0) return(NAN);

		signed word i = (signed word)n;
		if ((double)i != n || (i & 1) == 0) return(NAN);

		x = -x;
		neg = true;
	}

	if (x == 0.0) return(n > 0.0 ? x : INFINITY);

	double r = __fpexp(__ln(x) / n);
	return neg ? -r : r;
}

/* c^n <= m, for c >= 1 and n < 64 */
bool __powle (unsigned dword c, word n, unsigned dword m) {
	unsigned dword p = 1;

	for (word i = 0; i < n; i++) {
		if (p > m / c) return(false);
		p *= c;
	}

	return(true);
}

/* floor of the n-th root of m, n >= 2 */
unsigned dword __iroot (unsigned dword m, dword n) {
	if (n >= 64) return(m != 0 ? 1 : 0);

	unsigned dword r = 0;
	for (unsigned dword bit = (unsigned dword)1 << 32; bit != 0; bit >>= 1) {
		if (__powle(r | bit, (word)n, m)) r |= bit;
	}

	return(r);
}

/* rounds toward zero; 0 where there is no real root or n <= 0 */
dword dwroot (dword x, dword n) {
	if (n <= 0) return(0);
	if (n == 1) return(x);

	if (x >= 0) return((dword)__iroot((unsigned dword)x, n));
	if ((n & 1) == 0) return(0);

	return(-(dword)__iroot((unsigned dword)0 - (unsigned dword)x, n));
}

word wroot (word x, word n) {
	return((word)dwroot(__sext(x), __sext(n)));
}

/* floor(sqrt(x)); 0 for negative x */
dword dwsqrt (dword x) {
	if (x <= 0) return(0);
	return((dword)__isqrt((unsigned dword)x));
}

word wsqrt (word x) {
	return((word)dwsqrt(__sext(x)));
}
