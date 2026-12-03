#include <libt/string.h>
#include <string.h>

char *strcpy(char *dst, const char *src) {
	copystr(src, dst);
	return(dst);
}
