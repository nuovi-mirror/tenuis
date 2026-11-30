#include <libt/allocators/tsalloc.h>
#include <libt/stdio.h>

void main (void) {
	struct tsalloc_allocator *allocator = tsalloc_init(32);
	/* 32-word stack */

	tsalloc_push(allocator, (word)"ABC");
	tsalloc_push(allocator, (word)"DEF");
	tsalloc_push(allocator, (word)"ABC");
	tsalloc_push(allocator, (word)"DEF");

	word a, b;

	_, a = tsalloc_pop(allocator);
	_, b = tsalloc_pop(allocator);

	print(tstdout, (const byte *)a);
	print(tstdout, (const byte *)b);
	print(tstdout, "\n");

	tsalloc_swap(allocator);

	_, a = tsalloc_pop(allocator);
	_, b = tsalloc_pop(allocator);

	print(tstdout, (const byte *)a);
	print(tstdout, (const byte *)b);
	print(tstdout, "\n");
	
}
