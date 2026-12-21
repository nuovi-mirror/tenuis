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
	int eof;
	int err;
} FILE;

FILE *fopen (const char *path, const char *mode);
int fclose (FILE *file);

word fmodetomap (const char *mode);
void fvpath (const char *path, byte *out);

#define SEEK_SET 0
#define SEEK_CUR 1

size_t fread (void *ptr, size_t size, size_t n, FILE *file);
size_t fwrite (const void *ptr, size_t size, size_t n, FILE *file);
int fseek (FILE *file, long off, int whence);
long ftell (FILE *file);
void rewind (FILE *file);
int feof (FILE *file);
int ferror (FILE *file);
int remove (const char *path);

#include <stdio/puts.c>
#include <stdio/putchar.c>
#include <stdio/fmtvprint.c>
#include <stdio/printf.c>
#include <stdio/snprintf.c>

#include <stdio/fpath.c>
#include <stdio/fopen.c>
#include <stdio/fio.c>
#include <stdio/fclose.c>

#include <stdio/fmodetomap.c>

#endif
