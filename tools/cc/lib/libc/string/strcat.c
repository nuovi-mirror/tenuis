#include <libt/string.h>

char *strcat (char *dst, const char *str) {
	appendstr((byte *)dst, (const byte *)str);
	return(dst);
}
