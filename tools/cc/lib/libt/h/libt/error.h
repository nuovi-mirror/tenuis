#ifndef __libt_error_h_
#define __libt_error_h_

#define terrcode_generic 0
#define terrcode_ioerr 1
#define terrcode_dividebyzero 2
#define terrcode_modulobyzero 3

#define terrclass_fatal 0
#define terrclass_warning 1

void vmhalt (void);
void error (word code, word class, const byte *func, const byte *msg);

#include <error/error.c>

#endif
