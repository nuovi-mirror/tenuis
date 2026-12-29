#include <libt/math.h>

/* 2^k for -1022 <= k <= 1023 */
double __pow2i (signed word k) {
	unsigned dword b = (unsigned dword)(k + 1023) << 52;
	return(*(double *)&b);
}

double __fpexp (double x) {
	if (x != x) return(x);
	if (x > 709.782712893384) return(INFINITY);
	if (x < -745.1332191019412) return(0.0);

	signed word k = (signed word)(x * INV_LN2 + (x < 0.0 ? -0.5 : 0.5));
	double r = (x - k * LN2_HI) - k * LN2_LO;

	/* 1 + r(1 + r/2(1 + r/3(...))) */
	double p = 1.0;
	for (word i = 13; i > 0; i--) p = 1.0 + p * r / i;

	/* two stages, since 2^k may be out of range */
	signed word half = k / 2;
	return(p * __pow2i(half) * __pow2i(k - half));
}

double fpexp (double x, double b) {
	if (x == 0.0 || b == 1.0) return(1.0);
	if (x != x || b != b) return(NAN);

	unsigned word *w = (unsigned word *)&b;
	bool neg = (w[0] >> 31) != 0;
	bool odd = false;

	if (neg) {
		/* doubles of magnitude 2^53 or more are never odd */
		if (x > -9007199254740992.0 && x < 9007199254740992.0) {
			signed dword i = (signed dword)x;
			if ((double)i == x) odd = (i & 1) != 0;
			else if (b != 0.0 && b - b == 0.0) return(NAN);
		}

		b = -b;
	}

	double r;
	if (b == 0.0) r = x > 0.0 ? 0.0 : INFINITY;
	else if (b == 1.0) r = 1.0;
	else r = __fpexp(x * __ln(b));

	return(odd ? -r : r);
}

/* floor(e^n) */
global word __exp_tab32[22] = {
	1, 2, 7, 20, 54, 148,
	403, 1096, 2980, 8103, 22026, 59874,
	162754, 442413, 1202604, 3269017, 8886110, 24154952,
	65659969, 178482300, 485165195, 1318815734
};

global dword __exp_tab64[44] = {
	1LL, 2LL, 7LL,
	20LL, 54LL, 148LL,
	403LL, 1096LL, 2980LL,
	8103LL, 22026LL, 59874LL,
	162754LL, 442413LL, 1202604LL,
	3269017LL, 8886110LL, 24154952LL,
	65659969LL, 178482300LL, 485165195LL,
	1318815734LL, 3584912846LL, 9744803446LL,
	26489122129LL, 72004899337LL, 195729609428LL,
	532048240601LL, 1446257064291LL, 3931334297144LL,
	10686474581524LL, 29048849665247LL, 78962960182680LL,
	214643579785916LL, 583461742527454LL, 1586013452313430LL,
	4311231547115195LL, 11719142372802611LL, 31855931757113756LL,
	86593400423993746LL, 235385266837019985LL, 639843493530054949LL,
	1739274941520501047LL, 4727839468229346561LL
};

dword dwexp (dword x) {
	if (x < 0) return(0);
	if (x > 43) return(9223372036854775807LL);
	return(__exp_tab64[(word)x]);
}

word wexp (word x) {
	if (x < 0) return(0);
	if (x > 21) return(2147483647);
	return(__exp_tab32[x]);
}
