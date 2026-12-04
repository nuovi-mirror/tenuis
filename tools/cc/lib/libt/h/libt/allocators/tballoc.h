#ifndef __libt_allocators_tballoc_h_
#define __libt_allocators_tballoc_h_

struct tballoc_allocator {
	word size;
	word used;
	word *sptr;
	word *ptr;
};

word *tballoc_alloc (struct tballoc_allocator *allocator, word size);
struct tballoc_allocator *tballoc_init (word size);
bool tballoc_free (struct tballoc_allocator *allocator);
bool tballoc_reset (struct tballoc_allocator *allocator);

#include <allocators/tballoc.c>

#endif
