#include <libt/math.h>

double fptan (double a) { return(fpsine(a) / fpcosine(a)); }

/* (n << frac) / d, rounded to nearest. Saturates at +/-sat when the
 * integer part reaches limit. |n|, |d| < 2^62. */
dword __fixdiv (dword n, dword d, word frac, unsigned dword limit, dword sat) {
	bool neg = (n < 0) != (d < 0);
	unsigned dword un = (unsigned dword)(n < 0 ? -n : n);
	unsigned dword ud = (unsigned dword)(d < 0 ? -d : d);

	if (ud == 0) return(neg ? -sat : sat);

	unsigned dword q = un / ud;
	unsigned dword r = un % ud;
	if (q >= limit) return(neg ? -sat : sat);

	for (word i = 0; i < frac; i++) {
		q <<= 1;
		r <<= 1;

		if (r >= ud) {
			r -= ud;
			q |= 1;
		}
	}

	if (r >= ud - r && q < (unsigned dword)sat) q++;
	return(neg ? -(dword)q : (dword)q);
}

/* Q32.32, saturating */
dword dwtan (dword a) {
	dword s, c;
	s, c = __cordic_sincos(a);
	return(__fixdiv(s, c, 32, (unsigned dword)1 << 31, 9223372036854775807LL));
}

/* Q16.16, saturating */
word wtan (word a) {
	dword s, c;
	s, c = __cordic_sincos(__sext(a) << 16);
	return((word)__fixdiv(s, c, 16, (unsigned dword)1 << 15, 2147483647LL));
}

/* |x| <= 0.5 */
double __fpatan_series (double x) {
	double xx = x * x;
	double term = x;
	double result = x;

	for (word i = 1; i < 100; i++) {
		term *= -xx;

		double add = term / (2.0 * i + 1.0);
		double next = result + add;
		if (next == result) break;
		result = next;
	}

	return(result);
}

double fpatan (double a) {
	if (a > 1.0) return(PI / 2.0 - fpatan(1.0 / a));
	if (a < -1.0) return(-PI / 2.0 - fpatan(1.0 / a));
	if (a > 0.5) return(PI / 4.0 + __fpatan_series((a - 1.0) / (a + 1.0)));
	if (a < -0.5) return(-PI / 4.0 + __fpatan_series((a + 1.0) / (1.0 - a)));
	return(__fpatan_series(a));
}

/* Q32.32 */
dword dwatan (dword a) {
	dword big = (dword)1 << 61;
	dword z;

	if (a < big && a > -big) z = __cordic_atan2(a, (dword)1 << 32);
	else z = __cordic_atan2(a >> 2, (dword)1 << 30);

	return((z + ((dword)1 << 27)) >> 28);
}

/* Q16.16 */
word watan (word a) {
	dword z = __cordic_atan2(__sext(a), (dword)1 << 16);
	return((word)((z + ((dword)1 << 43)) >> 44));
}
