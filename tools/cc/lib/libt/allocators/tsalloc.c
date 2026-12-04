#include <libt/allocators/thalloc.h>
#include <libt/allocators/tsalloc.h>
#include <libt/memory.h>

struct tsalloc_allocator *tsalloc_init (word size) {
	word *raw = thalloc_alloc(size + align(sizeof(struct tsalloc_allocator)));
	if (raw == null) return(null);
	struct tsalloc_allocator *allocator = (struct tsalloc_allocator *)raw;
	allocator->size = size;
	allocator->data = raw + align(sizeof(struct tsalloc_allocator));
	allocator->pos = 0;
	return(allocator);
}

bool tsalloc_free (struct tsalloc_allocator *allocator) {
	if (allocator == null) return(false);
	if (!thalloc_free((word *)allocator)) return(false);
	return(true);
}	

bool tsalloc_push (struct tsalloc_allocator *allocator, word data) {
	if (allocator == null) return(false);
	if (allocator->size < allocator->pos + 1) return(false);
	allocator->data[allocator->pos] = data;
	allocator->pos++;
	return(true);
}

bool, word tsalloc_pop (struct tsalloc_allocator *allocator) {
	if (allocator == null) return(false, 0);
	if (allocator->pos - 1 < 0) return(false, 0);
	allocator->pos--;
	return(true, allocator->data[allocator->pos]);
}

bool tsalloc_dup (struct tsalloc_allocator *allocator) {
	if (allocator == null) return(false);
	word data;
	bool b;
	b, data = tsalloc_pop(allocator);
	if (!b) return(false);
	if (!tsalloc_push(allocator, data)) return(false);
	if (!tsalloc_push(allocator, data)) return(false);
	return(true);
}

bool tsalloc_swap (struct tsalloc_allocator *allocator) {
	if (allocator == null) return(false);
	word d0, d1;
	bool b;
	b, d0 = tsalloc_pop(allocator);
	if (!b) return(false);
	b, d1 = tsalloc_pop(allocator);
	if (!b) return(false);
	if (!tsalloc_push(allocator, d0)) return(false);
	if (!tsalloc_push(allocator, d1)) return(false);
	return(true);
}
