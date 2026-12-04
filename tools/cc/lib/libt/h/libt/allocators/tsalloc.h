#ifndef __libt_allocators_tsalloc_h_
#define __libt_allocators_tsalloc_h_

struct tsalloc_allocator {
	word *data;
	word pos;
	word size;
};

struct tsalloc_allocator *tsalloc_init (word size);
bool tsalloc_free (struct tsalloc_allocator *allocator);
bool tsalloc_push (struct tsalloc_allocator *allocator, word data);
bool, word tsalloc_pop (struct tsalloc_allocator *allocator);
bool tsalloc_dup (struct tsalloc_allocator *allocator);
bool tsalloc_swap (struct tsalloc_allocator *allocator);

#include <allocators/tsalloc.c>

#endif
