#ifndef __libc_h_stdio_
#define __libc_h_stdio_

#include <stdarg.h>

int puts (const char *str);
int putchar (int b);
word, word fmtvprint(bool b, word stream, byte *out, word buffsize, const byte *fmt, va_list *args);
word, word fmtprint(bool b, word stream, byte *out, word buffsize, const byte *fmt, ...);
int printf (const char *fmt, ...);
int snprintf (char *out, size_t size, const char *fmt, ...);

typedef struct FILE {
	dword offset;		/* current offset into the file */
	word vfd;		/* the virtual file descriptor */
	int eof;
	int err;
	int is_stream;		/* set if this is a stream, not a file */
	word stream;		/* tstdin, tstdout or tstderr */
	int pushed;		/* ungetc byte +1 or 0 if none */
} FILE;

#define stdin (&__stdin)
#define stdout (&__stdout)
#define stderr (&__stderr)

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
int fprintf (FILE *file, const char *fmt, ...);
int fputs (const char *str, FILE *file);
int fputc (int c, FILE *file);
int putc (int c, FILE *file);
int remove (const char *path);
int fgetc (FILE *file);
int getc (FILE *file);
int getchar (void);
int ungetc (int c, FILE *file);

#include <stdio/puts.c>
#include <stdio/putchar.c>
#include <stdio/fmtvprint.c>
#include <stdio/printf.c>
#include <stdio/snprintf.c>

#include <stdio/streams.c>
#include <stdio/fpath.c>
#include <stdio/fopen.c>
#include <stdio/fio.c>
#include <stdio/fprintf.c>
#include <stdio/fputs.c>
#include <stdio/fputc.c>
#include <stdio/fgetc.c>
#include <stdio/fclose.c>

#include <stdio/fmodetomap.c>

#endif
