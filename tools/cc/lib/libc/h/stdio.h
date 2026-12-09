#ifndef __libc_h_stdio_
#define __libc_h_stdio_

#include <stdarg.h>

int puts (const char *str);
int putchar (int b);
void fmtput(byte *buff, word size, word *i, word *t, byte c);
word, word fmtvprint(bool b, word stream, byte *out, word buffsize, const byte *fmt, va_list *args);
word, word fmtprint(bool b, word stream, byte *out, word buffsize, const byte *fmt, ...);
int printf (const char *fmt, ...);
int snprintf (char *out, size_t size, const char *fmt, ...);

typedef struct FILE {
	dword offset;		/* current offset into the file */
	word vfd;		/* the virtual file descriptor */
} FILE;

FILE *fopen (const char *path, const char *mode);
int fclose (FILE *file);

word fmodetomap (const char *mode);

#include <stdio/puts.c>
#include <stdio/putchar.c>
#include <stdio/fmtvprint.c>
#include <stdio/printf.c>
#include <stdio/snprintf.c>

#include <stdio/fopen.c>
#include <stdio/fclose.c>

#include <stdio/fmodetomap.c>

#endif
