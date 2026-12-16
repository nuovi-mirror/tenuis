#ifndef __libc_stdint_h_
#define __libc_stdint_h_

/* internal */
#define __u_byte_max (byte)(255)
#define __u_byte_min (byte)(0)
#define __byte_width 8

#define __word_max (word)(2147483647)
#define __u_word_max (word)(4294967295)
#define __word_min (word)(-2147483648)
#define __word_width 32

#define __dword_max (dword)(9223372036854775807)
#define __u_dword_max (dword)(18446744073709551615)
#define __dword_min (dword)(-9223372036854775808)
#define __dword_width 64

/* extern */

/* XXX no int8_t */
/* XXX no int16_t */
typedef word int32_t;				/* 32bit signed */
#define INT32_MAX __word_max
#define INT32_MIN __word_min
typedef dword int64_t;				/* 64bit signed */
#define INT64_MAX __dword_max
#define INT64_MIN __dword_min

typedef word int_fast8_t;			/* 32bit signed  */
#define INT_FAST8_MAX __word_max
#define INT_FAST8_MIN __word_min
typedef word int_fast16_t;			/* 32bit signed  */
#define INT_FAST16_MAX __word_max
#define INT_FAST16_MIN __word_min
typedef word int_fast32_t;			/* 32bit signed  */
#define INT_FAST32_MAX __word_max
#define INT_FAST32_MIN __word_min
typedef dword int_fast64_t;			/* 64bit signed  */
#define INT_FAST64_MAX __dword_max
#define INT_FAST64_MIN __dword_min

typedef word int_least8_t;			/* 32bit signed   */
#define INT_LEAST8_MAX __word_max
#define INT_LEAST8_MIN __word_min
typedef word int_least16_t;			/* 32bit signed   */
#define INT_LEAST16_MAX __word_max
#define INT_LEAST16_MIN __word_min
typedef word int_least32_t;			/* 32bit signed   */
#define INT_LEAST32_MAX __word_max
#define INT_LEAST32_MIN __word_min
typedef dword int_least64_t;			/* 64bit signed   */
#define INT_LEAST64_MAX __dword_max
#define INT_LEAST64_MIN __dword_min

typedef byte uint8_t;				/* 8bit unsigned  */
#define UINT8_MAX __u_byte_max
/* XXX no uint16_t */
typedef unsigned word uint32_t;			/* 32bit unsigned */
#define UINT32_MAX __u_word_max
typedef unsigned dword uint64_t;		/* 64bit unsigned */
#define UINT64_MAX __u_dword_max

typedef unsigned word uint_fast8_t;		/* 32bit unsigned */
#define UINT_FAST8_MAX __u_word_max
typedef unsigned word uint_fast16_t;		/* 32bit unsigned */
#define UINT_FAST16_MAX __u_word_max
typedef unsigned word uint_fast32_t;		/* 32bit unsigned */
#define UINT_FAST32_MAX __u_word_max
typedef unsigned dword uint_fast64_t;		/* 64bit unsigned */
#define UINT_FAST64_MAX __u_dword_max

typedef unsigned word uint_least8_t;		/* 32bit unsigned */
#define UINT_LEAST8_MAX __u_word_max
typedef unsigned word uint_least16_t;		/* 32bit usigned  */
#define UINT_LEAST16_MAX __u_word_max
typedef unsigned word uint_least32_t;		/* 32bit unsigned */
#define UINT_LEAST32_MAX __u_word_max
typedef unsigned dword uint_least64_t;		/* 64bit unsigned */
#define UINT_LEAST64_MAX __u_dword_max

typedef unsigned dword uintmax_t;		/* 64bit unsigned */
#define UINTMAX_MAX __u_dword_max
typedef unsigned word uintptr_t;		/* 32bit unsigned */
#define UINTPTR_MAX __u_word_max

#define WINT_WIDTH __word_width
#define WINT_MIN __word_min
#define WINT_MAX __word_max

#define UCHAR_WIDTH __byte_width
#define UCHAR_MIN __u_byte_min
#define UCHAR_MAX __u_byte_max

#endif
