#include <string.h>
#include <libt/string.h>

char *strchr (const char *s, int c) { return((char *)strindex((const byte *)s, (byte)c)); }
