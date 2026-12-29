#ifndef __libc_float_h_
#define __libc_float_h_

#include <ansi.h>
#include <stdint.h>
#include <libt/math.h> /* INFINITY, NAN */

/* XXX assumes a valid Tenuis processor */
/* IEEE schematics, all binary64 */

#define FLT_ROUNDS 1			/* rounds to nearest, IEEE */
#define FLT_EVAL_METHOD 1		/* all double */
#define FLT_HAS_SUBNORM 1		/* has sub, IEEE */
#define DBL_HAS_SUBNORM FLT_HAS_SUBNORM
#define LDBL_HAS_SUBNORM FLT_HAS_SUBNORM
#define FLT_RADIX 2
#define FLT_MANT_DIG 53
#define DBL_MANT_DIG FLT_MANT_DIG
#define LDBL_MANT_DIG FLT_MANT_DIG
#define FLT_DIG 15
#define DBL_DIG FLT_DIG
#define LDBL_DIG FLT_DIG
#define FLT_MIN_EXP -1021
#define DBL_MIN_EXP FLT_MIN_EXP
#define LDBL_MIN_EXP FLT_MIN_EXP
#define FLT_MAX_EXP 1024
#define DBL_MAX_EXP FLT_MAX_EXP
#define LDBL_MAX_EXP FLT_MAX_EXP
#define FLT_MAX 1.7976931348623157e+308
#define FLT_MIN 2.2250738585072014e-308
#define DBL_MAX FLT_MAX
#define DBL_MIN FLT_MIN
#define LDBL_MAX FLT_MAX
#define LDBL_MIN FLT_MIN
#define FLT_EPSILON 2.2204460492503131e-16
#define DBL_EPSILON FLT_EPSILON
#define LDBL_EPSILON FLT_EPSILON
#define FLT_MIN_10_EXP -307
#define DBL_MIN_10_EXP FLT_MIN_10_EXP
#define LDBL_MIN_10_EXP FLT_MIN_10_EXP
#define FLT_MAX_10_EXP 308
#define DBL_MAX_10_EXP FLT_MAX_10_EXP
#define LDBL_MAX_10_EXP FLT_MAX_10_EXP

#endif
