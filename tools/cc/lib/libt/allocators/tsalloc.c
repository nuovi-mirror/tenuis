#include <libt/allocators/thalloc.h>
#include <libt/allocators/tsalloc.h>

struct tsalloc_allocator *tsalloc_init (word size) {
	word *raw = thalloc_alloc(size + sizeof(struct tsalloc_allocator));
	if (raw == null) return(null);
	struct tsalloc_allocator *allocator = (struct tsalloc_allocator *)raw;
	allocator->size = size;
	allocator->data = raw + sizeof(struct tsalloc_allocator);
	allocator->pos = 0;
	return(allocator);
}

void tsalloc_free (struct tsalloc_allocator *allocator) {
	if (allocator == null) return;
	thalloc_free((word *)allocator);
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
	_, data = tsalloc_pop(allocator);
	tsalloc_push(allocator, data);
	tsalloc_push(allocator, data);
	return(true);
}

bool tsalloc_swap (struct tsalloc_allocator *allocator) {
	if (allocator == null) return(false);
	word d0, d1;
	_, d0 = tsalloc_pop(allocator);
	_, d1 = tsalloc_pop(allocator);
	if (!tsalloc_push(allocator, d0)) return(false);
	if (!tsalloc_push(allocator, d1)) return(false);
	return(true);
}
