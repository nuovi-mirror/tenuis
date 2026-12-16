#include <libt/threads.h>
#include <libt/allocators/thalloc.h>

word *thalloc_alloc (word size) {
	struct __libt_allocators_thalloc_block *b = null, *prev = null;
	word needed = size + 1;

	if (!__libt_allocators_thalloc_ready) {
		__libt_allocators_thalloc_freelist = (struct __libt_allocators_thalloc_block *)__libt_allocators_thalloc_backing;
		__libt_allocators_thalloc_freelist->size = __libt_allocators_thalloc_bsize; /* includes header size */
		__libt_allocators_thalloc_freelist->next = null;
		mutex_init(&__libt_allocators_thalloc_mutex);
		__libt_allocators_thalloc_ready = true;
	}

	mutex_lock(&__libt_allocators_thalloc_mutex);

	if (needed < 2) needed = 2;

	for (b = __libt_allocators_thalloc_freelist; b != null; b = b->next) {
		if (b->size >= needed) {
			if (b->size - needed >= 2) {
				struct __libt_allocators_thalloc_block *rest = (struct __libt_allocators_thalloc_block *)((word *)b + needed);

				rest->size = b->size - needed;
				rest->next = b->next;
				b->size = needed;

				if (prev == null) __libt_allocators_thalloc_freelist = rest; 
				else prev->next = rest;
			} else {
				if (prev == null) __libt_allocators_thalloc_freelist = b->next; 
				else prev->next = b->next;
			}

			mutex_unlock(&__libt_allocators_thalloc_mutex);
			return(word *)b + 1;
		}

		prev = b;
	}

	mutex_unlock(&__libt_allocators_thalloc_mutex);
	return(null);
}

bool thalloc_free (word *p) {
	struct __libt_allocators_thalloc_block *b, *curr = __libt_allocators_thalloc_freelist, *prev = null;

	if (p == null) return(false);
	b = (struct __libt_allocators_thalloc_block *)(p - 1);

	mutex_lock(&__libt_allocators_thalloc_mutex);

	while (curr != null && (word)curr < (word)b) {
		prev = curr;
		curr = curr->next;
	}

	b->next = curr;
	if (prev == null) __libt_allocators_thalloc_freelist = b;
	else prev->next = b;

	if (curr != null && (word *)b + b->size == (word *)curr) {
		b->size += curr->size;
		b->next = curr->next;
	}

	if (prev != null && (word *)prev + prev->size == (word *)b) {
		prev->size += b->size;
		prev->next = b->next;
	}

	mutex_unlock(&__libt_allocators_thalloc_mutex);
	return(true);
}

word thalloc_size (word *p) {
	struct __libt_allocators_thalloc_block *b;
	if (p == null) return(0);

	mutex_lock(&__libt_allocators_thalloc_mutex);
	b = (struct __libt_allocators_thalloc_block *)(p - 1);
	mutex_unlock(&__libt_allocators_thalloc_mutex);
	return (b->size - 1);
}
