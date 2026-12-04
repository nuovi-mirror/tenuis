#include <libt/allocators/thalloc.h>
#include <libt/memory.h>
#include <stdlib.h>

void *realloc (void *iptr, size_t nsize) {
	word words = thalloc_size (iptr);
	word size = words * sizeof(word);
	if (size >= nsize) size = nsize;
	byte *ptr = (byte *)malloc(nsize);
	copymemb(iptr, ptr, size);
	free(iptr);
	return(ptr);
}
