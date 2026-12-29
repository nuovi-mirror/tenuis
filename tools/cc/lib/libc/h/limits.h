#ifndef __libc_limits_h_
#define __libc_limits_h_

#include <ansi.h>
#include <stdint.h>

/* XXX uses internals of stdint.h */

#define CHAR_BIT __byte_width
#define MB_LEN_MAX 16
#define SCHAR_MIN 0
#define SCHAR_MAX __u_byte_max
#define UCHAR_MAX __u_byte_max
#define CHAR_MIN __u_byte_min
#define CHAR_MAX __u_byte_max
#define SHRT_MIN __word_min
#define SHRT_MAX __word_max
#define USHRT_MAX __u_word_max
#define INT_MIN __word_min
#define INT_MAX __word_max
#define UINT_MAX __u_word_max
#define LONG_MIN __word_min
#define LONG_MAX __word_max
#define ULONG_MAX __u_word_max
#define LLONG_MIN __dword_min
#define LLONG_MAX __dword_max
#define ULLONG_MAX __u_dword_max

#endif
