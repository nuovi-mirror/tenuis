#ifndef __libt_threads_h_
#define __libt_threads_h_

#include <libt/vm.h>
#include <libt/allocators/thalloc.h>

#ifndef THREAD_STACKSIZE
#define THREAD_STACKSIZE 256
#endif

/* what a thread's function is handed */
struct thread_args {
	byte **argv;
	word argc;
};

typedef void (*thread_fn)(struct thread_args *);

bool thread_exit (void);

bool thread_spawn (thread_fn fn, struct thread_args *args, word *set, word value);
bool thread_spawn_stack (word *stack, word words, thread_fn fn, struct thread_args *args, word *set, word value);

#include <threads/spawn.c>

#endif
