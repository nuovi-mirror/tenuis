#include <libt/allocators/thalloc.h>
#include <libt/memory.h>

void main (void) {
	word *ptr = thalloc_alloc(32);
	setmem(ptr, 0, 32);
}
