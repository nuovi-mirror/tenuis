#ifndef __libt_allocators_tballoc_h_
#define __libt_allocators_tballoc_h_

struct tballoc_allocator {
	word size;
	word used;
	word *sptr;
	word *ptr;
};

word *tballoc_alloc (struct tballoc_allocator *allocator, word size);
void tballoc_free (struct tballoc_allocator *allocator);

#include <allocators/tballoc.c>

#endif
