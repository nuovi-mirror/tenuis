#ifndef __ansi__
#define __ansi__

/* removed signed/unsigned distinction
 * since it cannot be assumed here */
#define unsigned
#define signed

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
#define CHAR_MAX 127
#define CHAR_MIN -127
#define SHRT_MAX INT_MAX
#define SHRT_MIN INT_MIN
#define LONG_MAX INT_MAX
#define LONG_MIN INT_MIN

#define ULLONG_MAX LLONG_MAX
#define UINT_MAX INT_MAX
#define USHRT_MAX SHRT_MAX
#define ULONG_MAX LONG_MAX

#define SCHAR_MAX CHAR_MAX
#define SCHAR_MIN CHAR_MIN

#define CHAR_BIT 8

#define MB_LEN_MAX 16

/* C types */
typedef word long;
typedef dword long long;
typedef word int;
typedef byte char;
typedef word short;
typedef float double;

/* fixed sizes */
typedef byte uint8_t;
typedef word uint32_t;
typedef dword uint64_t;

typedef byte int8_t;
typedef word int32_t;
typedef dword int64_t;

/* extras */
typedef word size_t;

/* bool, true, and false are already
 * language types, so we don't need
 * to define those */
typedef bool _Bool;

/* errno / error stuff */
global word errno = 0;

#define EBADF 1
#define EINVAL 2
#define EINTERNAL 3

#endif
