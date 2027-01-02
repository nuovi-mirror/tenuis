#ifndef __ansi__
#define __ansi__

/* remove things this cannot represent cleanly or easily */
#define register
#define auto
#define restrict 

/* define things it does represent
 * under different names */
#define NULL null
#define EOF -1

#define static global
/* XXX global is kinda like static but not really
 * it bootstraps definitions to program scope, but
 * does not make things private */


/* C types */
typedef word long;
typedef word long int;
typedef dword long long;
typedef dword long long int;
typedef word int;
typedef byte char;
typedef word short;
typedef word short int;
typedef double float;
/* XXX double is built-in */
/* typedef double long double; */

/* extras */
typedef unsigned word size_t;

/* commonly used without being included */
#include <stdint.h>
#include <errno.h>

#define EXIT_SUCCESS 0

#endif
