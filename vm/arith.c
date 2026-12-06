#ifndef arith_c_
#define arith_c_
#include "vm.h"

/* arithmetic that C leaves undefined for some operands. a guest program can
 * pick any operands, so each case is given a definite result here and none
 * of them can trap or confuse the host cpu. */

/* signed division and remainder, truncating toward zero, the remainder
 * taking the sign of the dividend. the divisor must not be zero: the callers
 * raise the divide by zero fault first.
 *
 * the most negative value divided by -1 overflows, and the host traps on it
 * (SIGFPE on x86), taking the whole VM down. like the rest of the
 * arithmetic it wraps instead: -2^31 / -1 = -2^31 and -2^31 % -1 = 0. */
static inline word sdivw (word a, word b) {
	if ((sword)b == -1) return (word)0 - a;
	return (word)((sword)a / (sword)b);
}

static inline word smodw (word a, word b) {
	if ((sword)b == -1) return 0;
	return (word)((sword)a % (sword)b);
}

static inline dword sdivd (dword a, dword b) {
	if ((sdword)b == -1) return (dword)0 - a;
	return (dword)((sdword)a / (sdword)b);
}

static inline dword smodd (dword a, dword b) {
	if ((sdword)b == -1) return 0;
	return (dword)((sdword)a % (sdword)b);
}

/* shifts. a count of the width of the value or more is undefined in C, and
 * hosts disagree on it. like x86, only the low bits of the count are used:
 * 5 for a word, 6 for a double word, so shifting a word by 32 shifts it by 0.
 * the right shifts are logical (zero fill). */
static inline word lshiftw (word a, word n) {
	return a << (n & 31u);
}

static inline word rshiftw (word a, word n) {
	return a >> (n & 31u);
}

static inline dword lshiftd (dword a, dword n) {
	return a << (n & 63u);
}

static inline dword rshiftd (dword a, dword n) {
	return a >> (n & 63u);
}

#endif
