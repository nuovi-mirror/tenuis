#include <libt/math.h>

/* XXX uses internals of pow.c from libt/math.h */

double fproot (double x, double n) {
	if (x != x || n != n || n == 0.0 || n - n != 0.0) return(NAN);

	bool neg = false;
	if (x < 0.0) {
		/* real roots of negatives; odd n only */
		if (n < -2147483647.0 || n > 2147846347.0) return(NAN);

		signed word i = (signed word)n;
		if ((double)i != n || (i & 1) == 0) return(NAN);

		x = -x;
		neg = true;
	}

	if (x == 0.0) return(n > 0.0 ? x : INFINITY);

	double r = fpexp(__ln(x) / n, EULER);
	return neg ? -r : r;
}

dword dwroot (dword x, dword n) {
	if (n == 0) return(0);

	bool neg = false;
	if (x < 0) {
		/* real roots of negatives; odd n only */
		if (n < -2147483647 || n > 2147846347) return(0);

		signed word i = (signed word)n;
		if (i & 1 == 0) return(0);

		x = -x;
		neg = true;
	}

	if (x == 0) return(n > 0 ? x : 0);

	dword r = dwexp(__ln(x) / n, (dword)EULER);
	return neg ? -r : r;
}

word wroot (word x, word n) {
	if (n == 0) return(0);

	bool neg = false;
	if (x < 0) {
		/* real roots of negatives; odd n only */
		if (n < -2147483647 || n > 2147846347) return(0);

		signed word i = (signed word)n;
		if (i & 1 == 0) return(0);

		x = -x;
		neg = true;
	}

	if (x == 0) return(n > 0 ? x : 0);

	word r = wexp(__ln(x) / n, (word)EULER);
	return neg ? -r : r;
}

/* XXX deprecated */
double fpsqrt (double x) {
	double ans;
	double prev;

	if (x < 0) return(0);
	if (x == 0) return(0);

	ans = x;

	while (1) {
		prev = ans;
		ans = (ans + x / ans) / 2;
		if (ans == prev) break;
	}

	return(ans);
}

/* XXX deprecated */
dword dwsqrt (dword x) {
	dword ans;
	dword prev;

	if (x < 0) return(0);
	if (x == 0) return(0);

	ans = x;

	while (1) {
		prev = ans;
		ans = ans / 2 + (x / ans) / 2;
		if (ans >= prev) break;
	}

	return(ans);
}

/* XXX deprecated */
word wsqrt (word x) {
	word ans;
	word prev;

	if (x < 0) return(0);
	if (x == 0) return(0);

	ans = x;

	while (1) {
		prev = ans;
		ans = ans / 2 + (x / ans) / 2;
		if (ans >= prev) break;
	}

	return(ans);
}
