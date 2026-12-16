#include <libt/threads.h>
#include <libt/atomics.h>

bool semaphore_init (struct semaphore *s, word initial, word max) {
	if (s == null) return(false);
	if (max == 0 || initial > max) return(false);
	s->max = max;
	atomic_store(&s->count, initial);
	return(true);
}

bool semaphore_free (struct semaphore *s) { return(true); }

void semaphore_wait (struct semaphore *s) {
	word n;
	for (;;) {
		n = atomic_load(&s->count);
		if (n > 0 && atomic_cas(&s->count, n, n - 1) == n) return;
	}
}

bool semaphore_trywait (struct semaphore *s) {
	word n = atomic_load(&s->count);
	return(n > 0 && atomic_cas(&s->count, n, n - 1) == n);
}

void semaphore_post (struct semaphore *s) {
	word n;
	for (;;) {
		n = atomic_load(&s->count);
		if (n < s->max && atomic_cas(&s->count, n, n + 1) == n) return;
	}
}
