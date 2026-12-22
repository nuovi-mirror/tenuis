#include <stdarg.h>
#include <stdio.h>

int fprintf (FILE *file, const char *fmt, ...) {
	if (file == NULL || fmt == NULL) { errno = EINVAL; return(EOF); }

	struct __fmtout o;
	o.kind = 2;
	o.file = file;
	o.total = 0;
	o.used = 0;
	o.failed = false;

	va_list args;
	va_start(args, fmt);
	__fmtrun(&o, fmt, &args);
	va_end(args);

	__fmtflush(&o);
	if (o.failed) return(EOF);
	return(o.total);
}
