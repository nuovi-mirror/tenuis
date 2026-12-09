#include <stdlib.h>

/* memcpy is safe for memove since it wraps copymemb, which wraps 
 * copymem, which wraps floopcpyfhirfhirr, which is safe for
 * overlapping dst and src, so we can just wrap memcpy */

void *memmove (void *dst, const void *src, size_t len) {
	return(memcpy(dst, src, len));
}
