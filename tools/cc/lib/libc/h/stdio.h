#ifndef __libc_h_stdio_
#define __libc_h_stdio_

#include <stdarg.h>

int puts (const char *str);
void fmtput(byte *buff, word size, word *i, word *t, byte c);
word, word fmtvprint(bool b, word stream, byte *out, word buffsize, const byte *fmt, va_list *args);
word, word fmtprint(bool b, word stream, byte *out, word buffsize, const byte *fmt, ...);
int printf (const char *fmt, ...);
int snprintf (char *out, size_t size, const char *fmt, ...);

#include <stdio/puts.c>
#include <stdio/fmtvprint.c>
#include <stdio/printf.c>
#include <stdio/snprintf.c>

#endif
