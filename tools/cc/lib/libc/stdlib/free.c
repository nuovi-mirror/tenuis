#include <libt/allocators/thalloc.h>

void free (void *ptr) {
	thalloc_free((word *)ptr);
}
