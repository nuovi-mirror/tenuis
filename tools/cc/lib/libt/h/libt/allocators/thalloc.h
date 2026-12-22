#ifndef __libt_allocators_thalloc_h_
#define __libt_allocators_thalloc_h_

#ifndef THALLOC_HEAPSIZE
#define THALLOC_HEAPSIZE 32768
#endif

#define __libt_allocators_thalloc_bsize THALLOC_HEAPSIZE


struct __libt_allocators_thalloc_block {
	word size; /* in words */
	struct __libt_allocators_thalloc_block *next; /* free blocks only */
};

struct __libt_allocators_thalloc_block *__libt_allocators_thalloc_freelist;
word __libt_allocators_thalloc_backing[__libt_allocators_thalloc_bsize];
bool __libt_allocators_thalloc_ready = false;

word *thalloc_alloc (word size);
bool thalloc_free (word *ptr);
word thalloc_size (word *ptr);

#include <libt/threads.h>

global struct mutex __libt_allocators_thalloc_mutex;

#include <allocators/thalloc.c>

#endif
