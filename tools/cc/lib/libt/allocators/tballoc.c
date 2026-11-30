#include <libt/allocators/thalloc.h>
#include <libt/allocators/tballoc.h>
#include <libt/memory.h>

word *tballoc_alloc (struct tballoc_allocator *allocator, word size) {
	word *result;
	if (allocator == null) return(null);
	if (size > allocator->size - allocator->used) return(null);
	result = allocator->ptr;
	allocator->ptr += size;
	allocator->used += size;
	return(result);
}

void tballoc_reset (struct tballoc_allocator *allocator) {
	if (allocator == null) return;
	allocator->ptr = allocator->sptr;
	allocator->used = 0;
}

struct tballoc_allocator *tballoc_init (word size) {
	word header = align(sizeof(struct tballoc_allocator));
	word *raw = thalloc_alloc(size + header);
	struct tballoc_allocator *allocator;

	if (raw == null) return(null);
	allocator = (struct tballoc_allocator *)raw;
	allocator->sptr = raw + header;
	allocator->ptr = allocator->sptr;
	allocator->size = size;
	allocator->used = 0;

	return(allocator);
}

void tbtballoc_free (struct tballoc_allocator *allocator) {
	if (allocator == null) return;
	thalloc_free((word*)allocator);
}
