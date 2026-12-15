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

/* C types */
typedef word long;
typedef dword long long;
typedef word int;
typedef byte char;
typedef word short;
typedef double float;

/* extras */
typedef unsigned word size_t;

/* commonly used without being included */
#include <stdint.h>
#include <errno.h>

#endif
