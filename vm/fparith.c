#ifndef fparith_c_
#define fparith_c_
#include "vm.h"
#include <float.h>
#include <math.h>
#include <string.h>

#if (FLT_EVAL_METHOD != 0) && (FLT_EVAL_METHOD != 1)
#error "floating-point needs strict double evaluation (on x86 use SSE2: -msse2 -mfpmath=sse)"
#endif

_Static_assert(sizeof(double) == sizeof(dword), "double must be 64 bits");
_Static_assert(FLT_RADIX == 2 && DBL_MANT_DIG == 53, "double must be IEEE binary64");

#define FPQNAN ((dword)0x7FF8000000000000ull)

/* register bits -> host double */
static inline __attribute__((always_inline)) double fpval (dword bits) {
	double d;
	memcpy(&d, &bits, sizeof d);
	return d;
}

/* host double -> register bits, as the result of an instruction */
static inline __attribute__((always_inline)) dword fpres (double d) {
	dword bits;
	if (d != d) return FPQNAN;
	memcpy(&bits, &d, sizeof bits);
	return bits;
}

static inline __attribute__((always_inline)) dword fpop_add (dword a, dword b) { return fpres(fpval(a) + fpval(b)); }
static inline __attribute__((always_inline)) dword fpop_sub (dword a, dword b) { return fpres(fpval(a) - fpval(b)); }
static inline __attribute__((always_inline)) dword fpop_mul (dword a, dword b) { return fpres(fpval(a) * fpval(b)); }

/* dividing by zero is not a fault: it gives +-inf, or NaN for 0/0 */
static inline __attribute__((always_inline)) dword fpop_div (dword a, dword b) { return fpres(fpval(a) / fpval(b)); }

/* the remainder of a truncated division, the sign following the dividend
 * (C fmod). The result is exact. NaN if b is zero or a is infinite */
static inline __attribute__((always_inline)) dword fpop_mod (dword a, dword b) { return fpres(fmod(fpval(a), fpval(b))); }

static inline __attribute__((always_inline)) dword fpop_sqrt (dword a) { return fpres(sqrt(fpval(a))); }

/* integer -> double, rounded to nearest even where it does not fit */
static inline __attribute__((always_inline)) dword fpcv_itof (dword a) { return fpres((double)(sdword)a); }
static inline __attribute__((always_inline)) dword fpcv_uitof (dword a) { return fpres((double)a); }

/* double -> integer, truncating toward zero. These saturate instead of
 * being undefined: NaN gives 0, and an out of range value gives the
 * nearest value that fits (for unsigned, anything negative gives 0) */
static inline __attribute__((always_inline)) dword fpcv_ftoi (dword a) {
	double d = fpval(a);
	if (d != d) return 0;
	if (d >= 9223372036854775808.0) return (dword)INT64_MAX;
	if (d <= -9223372036854775808.0) return (dword)INT64_MIN;
	return (dword)(sdword)d;
}

static inline __attribute__((always_inline)) dword fpcv_ftoui (dword a) {
	double d = fpval(a);
	if (d != d) return 0;
	if (d <= 0.0) return 0;
	if (d >= 18446744073709551616.0) return (dword)UINT64_MAX;
	return (dword)d;
}

/* double -> signed word, saturating like fpcv_ftoi but at 32 bits */
static inline __attribute__((always_inline)) word fpcv_ftow (dword a) {
	double d = fpval(a);
	if (d != d) return 0;
	if (d >= 2147483648.0) return (word)INT32_MAX;
	if (d <= -2147483648.0) return (word)INT32_MIN;
	return (word)(sword)d;
}

#endif
