#include <libt/string.h>
#include <stdio.h>

int fputs (const char *str, FILE *file) {
	if (file == NULL || str == NULL) { errno = EINVAL; return(EOF); }

	word len = lenofstr(str);
	if (len != 0 && fwrite(str, 1, len, file) != len) return(EOF);
	return(0);
}
