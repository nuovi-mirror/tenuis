#include <libt/allocators/tballoc.h>
#include <libt/memory.h>

void main(void) {
	struct tballoc_allocator *allocator = tballoc_init(128);
	word *data = tballoc_alloc(allocator, 32);
	setmem(data, 'A', 32);
}
