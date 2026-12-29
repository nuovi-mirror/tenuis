#include <libt/math.h>

double __ln(double x) {
	unsigned word *w = (unsigned word *)&x; /*w[0] = high, w[1] = low */
	signed word k = 0;

	/* special cases */
	if (((w[0] << 1) | w[1]) == 0) return -INFINITY; /* +0 or -0 */
	if (w[0] >= 0x7FF00000) { /* negative, infinity or NaN */
		if (x != x || (w[0] == 0x7FF00000 && w[1] == 0)) return(x); /* NaN or +infinity */
		return NAN; /* negative */
	}

	if (w[0] < 0x00100000) { /* subnormal */
		x *= 18014398509481984.0; /* 2^54 */
		k = -54;
	}

	/* x = 2^k * m, with m in [sqrt(2)/2, sqrt(2)) */
	unsigned word hx = w[0] + (0x3FF00000 - 0x3FE6A09E);
	k += (signed word)(hx >> 20) - 1023;
	w[0] = (hx & 0x000FFFFF) + 0x3FE6A09E;

	/* __ln(m) */
	double f = x - 1.0;
	double s = f / (2.0 + f);
	double z = s * s;
	double R = 2.0 * z * (1.0/3 + z * (1.0/5 + z * (1.0/7 + z * (1.0/9 + z * (1.0/11 + z * (1.0/13 + z * (1.0/15 + z * (1.0/17 + z * (1.0/19)))))))));

	/* __ln(x) = k*__ln(2) + __ln(m) */
	double ln2_hi = 6.93147180369123816490e-01;
	double ln2_lo = 1.90821492927058770002e-10;

	return k * ln2_hi + (f - (s * (f - R) - k * ln2_lo));
}

/* splits finite x > 0 into 2^k * m, with m in [sqrt(2)/2, sqrt(2)) */
double, word __logsplit (double x) {
	unsigned word *w = (unsigned word *)&x;
	word k = 0;

	if (w[0] < 0x00100000) { /* subnormal */
		x *= 18014398509481984.0; /* 2^54 */
		k = -54;
	}

	unsigned word hx = w[0] + (0x3FF00000 - 0x3FE6A09E);
	k += (signed word)(hx >> 20) - 1023;
	w[0] = (hx & 0x000FFFFF) + 0x3FE6A09E;

	return(x, k);
}

double __fplog2 (double x) {
	if (!(x > 0.0) || x - x != 0.0) return(__ln(x));

	double m;
	word k;
	m, k = __logsplit(x);
	return((double)k + __ln(m) * INV_LN2);
}

double __fplog10 (double x) {
	if (!(x > 0.0) || x - x != 0.0) return(__ln(x));

	double m;
	word k;
	m, k = __logsplit(x);
	return(k * LOG10_2HI + (k * LOG10_2LO + __ln(m) * INV_LN10));
}

double fplog(double x, double b) {
	if (!(b > 0.0) || b == 1.0 || b - b != 0.0) return(NAN);
	if (b == 2.0) return(__fplog2(x));
	if (b == 10.0) return(__fplog10(x));
	return(__ln(x) / __ln(b));
}

/* floor(log_b(x)); -1 if x <= 0 or b < 2 */
dword dwlog(dword x, dword b) {
	if (x <= 0 || b < 2) return(-1);

	dword r = 0;
	while (x >= b) {
		x /= b;
		r += 1;
	}

	return(r);
}

word wlog(word x, word b) {
	return((word)dwlog(__sext(x), __sext(b)));
}
