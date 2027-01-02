#include <stdio.h>

int fputc (int c, FILE *file) {
	if (file == NULL) { errno = EINVAL; return(EOF); }

	byte b = (byte)c;
	if (fwrite(&b, 1, 1, file) != 1) return(EOF);
	return((int)b);
}

int putc (int c, FILE *file) { return(fputc(c, file)); }
