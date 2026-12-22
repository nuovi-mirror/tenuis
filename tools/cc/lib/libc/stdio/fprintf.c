#include <stdarg.h>
#include <stdio.h>

/* output past 4095 bytes is cut off */
int fprintf (FILE *file, const char *fmt, ...) {
	if (file == NULL || fmt == NULL) { errno = EINVAL; return(EOF); }

	byte buff[4096];
	va_list args;
	va_start(args, fmt);

	word written;
	written, _ = fmtvprint(false, 0, buff, sizeof(buff), fmt, &args);
	va_end(args);

	if (written != 0 && fwrite(buff, 1, written, file) != written) return(EOF);
	return(written);
}
