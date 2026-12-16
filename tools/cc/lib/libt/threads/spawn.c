/* words thread_spawn_stack puts at the bottom of a new stack: value, set,
 * args, the argument count, and the return address */
#define THREAD_FRAMEWORDS 5

#include <libt/allocators/thalloc.h>

bool thread_spawn_stack (word *stack, word words, thread_fn fn, struct thread_args *args, word *set, word value) {
	if (stack == null || fn == null || set == null) return(false);
	if (words <= THREAD_FRAMEWORDS) return(false);	/* no room to run */

	stack[0] = value;
	stack[1] = (word)set;
	stack[2] = (word)args;
	stack[3] = 1;				/* fn takes one argument */
	stack[4] = (word)thread_exit;		/* fn returns to here */

	/* push stores at sp + 1 and pop reads at sp, so sp is the address of
	 * the top word, the return address, not the one after it */
	return(vmspawn((word)(stack + THREAD_FRAMEWORDS - 1), (word)fn));
}

bool thread_spawn (thread_fn fn, struct thread_args *args, word *set, word value) {
	word *stack = thalloc_alloc(THREAD_STACKSIZE);

	if (stack == null) return(false);
	if (thread_spawn_stack(stack, THREAD_STACKSIZE, fn, args, set, value)) return(true);

	thalloc_free(stack);
	return(false);
}
