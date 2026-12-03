#include <libt/memory.h>
#include <string.h>

void *memset (void *dst, int c, size_t len) {
	byte *d = (byte *)dst;
	byte value = (byte)c;

	setmemb(d, value, len);
	return dst;
}
