#include <stdarg.h>
#include <libt/stdio.h>

int snprintf (char *out, size_t size, const byte *fmt, ...) {
	va_list args;
	va_start(args, fmt);

	word would;
	_, would = fmtvprint(false, 0, out, size, fmt, &args);

	va_end(args);
	return(would);
}
