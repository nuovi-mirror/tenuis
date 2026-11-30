#ifndef __libt_allocators_thalloc_h_
#define __libt_allocators_thalloc_h_

#ifndef thalloc_size
#define __libt_allocators_thalloc_bsize 4096
#endif

#ifndef __libt_allocators_thalloc_bsize
#define __libt_allocator_thalloc_bszie thalloc_size
#endif

struct __libt_allocators_thalloc_block {
	word size; /* in words */
	struct __libt_allocators_thalloc_block *next; /* free blocks only */
};

struct __libt_allocators_thalloc_block *__libt_allocators_thalloc_freelist;
word __libt_allocators_thalloc_backing[__libt_allocators_thalloc_bsize];
bool __libt_allocators_thalloc_ready = false;

word *thalloc_alloc (word size);
void thalloc_free (word *ptr);

#include <allocators/thalloc.c>

#endif
