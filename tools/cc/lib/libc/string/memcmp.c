#include <libt/memory.h>
#include <string.h>

int memcmp (const void *b1, const void *b2, size_t len) {
	if (len == 0 || b1 == null || b2 == null) return(0);

	if (cmpmemb((const byte *)b1, (const byte *)b2, (word)len)) return(0);

	const unsigned char *p1 = b1;
	const unsigned char *p2 = b2;

	while (len != 0) {
		if (*p1 != *p2) return(*p1 - *p2);
		++p1;
		++p2;
		len--;
	}

	return(0);
}
