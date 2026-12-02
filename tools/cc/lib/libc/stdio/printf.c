#include <libt/stdio.h>
#include <stdarg.h>
#include <stdio.h>

int printf (const byte *fmt, ...) {
	va_list args;
	va_start(args, fmt);

	word written;
	written, _ = fmtvprint(true, tstdout, null, 0, fmt, &args);

	va_end(args);
	return(written);
}
