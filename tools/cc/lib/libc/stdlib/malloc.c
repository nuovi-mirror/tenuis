#include <libt/allocators/thalloc.h>
#include <stdlib.h>

void *malloc (size_t size) {
	word words = align(size);
	byte *bptr = (byte *)thalloc_alloc(size);
	void *ptr = (void *)bptr;
	return(ptr);
}
