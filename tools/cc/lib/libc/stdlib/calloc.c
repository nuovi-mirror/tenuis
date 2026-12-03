#include <libt/memory.h>
#include <stdlib.h>

void *calloc (size_t num, size_t psize) {
	word size = num * psize;
	byte *ptr = (byte *)malloc(size);
	setmemb(ptr, 0, size);
	return(ptr);
}
