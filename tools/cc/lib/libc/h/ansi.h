#ifndef __ansi__
#define __ansi__

/* remove things this cannot represent
 * cleanly or easily */
#define register
#define auto
#define volatile
#define restrict 

/* define things it does represent
 * under different names */
#define NULL null
#define EOF -1

/* define sizes of types */
#define LLONG_MAX 9223372036854775807
#define LLONG_MIN -9223372036854775807
#define INT_MAX 2147483647
#define INT_MIN -2147483648
#define CHAR_MAX 256
#define CHAR_MIN 0
#define SHRT_MAX INT_MAX
#define SHRT_MIN INT_MIN
#define LONG_MAX INT_MAX
#define LONG_MIN INT_MIN

#define ULLONG_MAX 18446744073709551615
#define UINT_MAX 4294967295
#define USHRT_MAX UINT_MAX
#define ULONG_MAX UINT_MAX


#define MB_LEN_MAX 16

/* C types */
typedef word long;
typedef dword long long;
typedef word int;
typedef byte char;
typedef word short;
typedef double float;

/* fixed sizes
 * XXX no signed byte or 16bit type can be provided */
typedef dword int64_t;
typedef word int32_t;

typedef unsigned dword uint64_t;
typedef unsigned word uint32_t;
typedef unsigned byte uint8_t;

/* extras */
typedef word size_t;

/* bool, true, and false are already language types, so we don't need
 * to define those */
typedef bool _Bool;

/* errno / error stuff */
global word errno = 0;

#define EBADF 1
#define EINVAL 2
#define EINTERNAL 3

#endif
