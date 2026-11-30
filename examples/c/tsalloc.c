#include <libt/allocators/tsalloc.h>
#include <libt/error.h>
#include <libt/stdio.h>

void main (void) {
	struct tsalloc_allocator *allocator = tsalloc_init(32);
	/* 32-word stack */

	if (!tsalloc_push(allocator, (word)"ABC")) error(terrcode_generic, terrclass_fatal, "main", "failed to push");
	if (!tsalloc_push(allocator, (word)"DEF")) error(terrcode_generic, terrclass_fatal, "main", "failed to push");
	if (!tsalloc_push(allocator, (word)"ABC")) error(terrcode_generic, terrclass_fatal, "main", "failed to push");
	if (!tsalloc_push(allocator, (word)"DEF")) error(terrcode_generic, terrclass_fatal, "main", "failed to push");

	word a, b;
	bool bo;

	bo, a = tsalloc_pop(allocator);
	if (!bo) error(terrcode_generic, terrclass_fatal, "main", "failed to pop");
	bo, b = tsalloc_pop(allocator);
	if (!bo) error(terrcode_generic, terrclass_fatal, "main", "failed to pop");

	print(tstdout, (const byte *)a);
	print(tstdout, (const byte *)b);
	print(tstdout, "\n");

	tsalloc_swap(allocator);

	bo, a = tsalloc_pop(allocator);
	if (!bo) error(terrcode_generic, terrclass_fatal, "main", "failed to pop");
	bo, b = tsalloc_pop(allocator);
	if (!bo) error(terrcode_generic, terrclass_fatal, "main", "failed to pop");

	print(tstdout, (const byte *)a);
	print(tstdout, (const byte *)b);
	print(tstdout, "\n");
	
}
