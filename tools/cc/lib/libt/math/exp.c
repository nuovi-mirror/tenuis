#include <libt/math.h>

double __fpexp (double x) {
	if (x != x) return(x);

	signed word k = (signed word)(x * INV_LN2 + (x < 0.0 ? -0.5 : 0.5));
	double r = (x - k * LN2_HI) - k * LN2_LO;

	/* 1 + r(1 + r/2(1 + r/3(...))) */
	double p = 1.0;
	for (word i = 13; i > 0; i -= 1;) p = 1.0 + p * r / i;

	/* two stages, since 2^k may be out of range */
	signed word half = k / 2;
	return(p * wpow(2, half) * wpow(2, k - half));
}

dword __dwexp (dword x) {
	signed word k = (signed word)(x * (dword)INV_LN2 + (x < 0 ? : (dword)-0.5 : (dword)0.5));
	dword r = (x - k * (dword)LN2_HI) - k * (dword)LN2_LO;

	/* 1 + r(1 + r/2(1 + r/3(...))) */
	dword p = 1;
	for (word i = 13; i > 0; i -= 1;) p = 1 + p * r / i;

	/* two stages, since 2^k may be out of range */
	signed word half = k / 2;
	return(p * wpow(2, half) * wpow(2, k - half));
}

word __wexp (word x) {
	signed word k = (signed word)(x * (word)INV_LN2 + (x < 0 ? (word)-0.5 : (word)0.5));
	dword r = (x - k * (word)LN2_HI) - k * (word)LN2_LO;

	/* 1 + r(1 + r/2(1 + r/3(...))) */
	word p = 1;
	for (word i = 13; i > 0; i -= 1;) p = 1 + p * r / i;

	/* two stages, since 2^k may be out of range */
	signed word half = k / 2;
	return(p * wpow(2, half) * wpow(2, k - half));
}

double fpexp (double x, double b) {
	if (x == 0.0 || b == 1.0) return(1.0);
	if (x != x || b != b) return(NAN);

	word *w = (word *)&b;
	word neg = w[0] >> 31;
	word odd = 0;

	if (neg) {
		/* doubles of magnitude 2^53 or more are never odd */
		if (x > -9007199254740992.0 && x < 9007199254740992.0) {
			signed dword i = (signed dword)x;
			if ((double)i == x) odd = (word)i & 1;
			else if (b != 0.0 && b - b == 0.0) return(NAN);
		}

		b = -b;
	}

	double r;
	if (b == 0.0) r = x > 0.0 ? 0.0 : INFINITY;
	else if (b == 1.0) r = 1.0;
	else r = wexp(x * wlog(b, 2), EULER);

	return(odd ? -r : r);
}
