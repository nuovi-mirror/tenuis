#ifndef __libt_threads_h_
#define __libt_threads_h_

#ifndef THREAD_STACKSIZE
#define THREAD_STACKSIZE 256
#endif

struct mutex {
	word taken;
};

struct semaphore {
	word count;
	word max;
};

/* mutexes */
bool mutex_init (struct mutex *m);
bool mutex_free (struct mutex *m);
void mutex_lock (struct mutex *m);
bool mutex_trylock (struct mutex *m);
void mutex_unlock (struct mutex *m);

#include <threads/mutexes.c>

#include <libt/vm.h>
#include <libt/allocators/thalloc.h>

typedef void (*thread_fn)(byte *);

bool thread_spawn (thread_fn fn, byte *arg, word *set, word value);
bool thread_spawn_stack (word *stack, word words, thread_fn fn, byte *arg, word *set, word value);
bool thread_exit (void);

/* semaphores */
bool semaphore_init (struct semaphore *s, word initial, word max);
bool semaphore_free (struct semaphore *s);
void semaphore_wait (struct semaphore *s);
bool semaphore_trywait (struct semaphore *s);
void semaphore_post (struct semaphore *s);

#include <threads/spawn.c>

#include <threads/semaphores.c>

#endif
