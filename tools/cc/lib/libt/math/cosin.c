#include <libt/math.h>

double fpcosine (double a) {
	if (a - a != 0.0) return(NAN);
	return(__sinq(a < 0.0 ? -a : a, 1));
}

/* Q32.32 */
dword dwcosine (dword a) {
	dword s, c;
	s, c = __cordic_sincos(a);
	return((c + ((dword)1 << 27)) >> 28);
}

/* Q16.16 */
word wcosine (word a) {
	dword s, c;
	s, c = __cordic_sincos(__sext(a) << 16);
	return((word)((c + ((dword)1 << 43)) >> 44));
}
