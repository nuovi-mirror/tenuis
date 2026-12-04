#include <libt/allocators/thalloc.h>
#include <libt/memory.h>
#include <stdlib.h>

void *malloc (size_t size) {
	word words = align(size);
	byte *bptr = (byte *)thalloc_alloc(words);
	void *ptr = (void *)bptr;
	return(ptr);
}
