#include <libt/stdio.h>
#include <libt/numbers.h>
#include <libt/atomics.h>
#include <libt/threads.h>

#define NTHREADS 4
#define MUTEX_ITERS 20000
#define SEM_ITERS 20
#define SEM_MAX 2

word checks, fails;

/* shared state for the threaded tests */
struct mutex lock;
struct semaphore slots;
word counter;		/* plain word, only ever touched while holding lock */
word active;		/* threads currently holding a permit */
word peak;		/* most threads ever seen holding a permit at once */
word done[NTHREADS];
word thread_iters;	/* every thread reads its iteration count here */

void show (byte *label, word n) {
	byte b[32];
	word i;

	for (i = 0; i < 32; i++) b[i] = 0;
	wordtostr(b, 32, n);
	print(tstdout, label);
	print(tstdout, b);
	print(tstdout, "\n");
}

void check (byte *what, word got, word want) {
	checks = checks + 1;
	if (got == want) return;
	fails = fails + 1;
	print(tstdout, "FAIL ");
	print(tstdout, what);
	print(tstdout, "\n");
	show("  got:  ", got);
	show("  want: ", want);
}

/* raise peak to v if v is larger, without losing a concurrent update */
void note_peak (word v) {
	word p;

	for (;;) {
		p = atomic_load(&peak);
		if (v <= p) return;
		if (atomic_cas(&peak, p, v) == p) return;
	}
}

/* increments counter with a deliberately slow read-modify-write (read, wait,
 * write back), so updates are lost unless the mutex really excludes the
 * other threads */
void locker (byte *arg) {
	word iters_in = *(word *)arg;
	word i, j, tmp;

	for (i = 0; i < iters_in; i++) {
		mutex_lock(&lock);
		tmp = counter;
		for (j = 0; j < 10; j++) note_peak(0);
		counter = tmp + 1;
		mutex_unlock(&lock);
	}
}

/* holds a permit while sampling how many threads hold one */
void limited (byte *arg) {
	word iters_in = *(word *)arg;
	word i, j;

	for (i = 0; i < iters_in; i++) {
		semaphore_wait(&slots);
		note_peak(atomic_add(&active, 1) + 1);
		for (j = 0; j < 2000; j++) note_peak(atomic_load(&active));
		atomic_add(&active, 0 - 1);
		semaphore_post(&slots);
	}
}

/* run fn on NTHREADS threads, then wait for every one to finish */
bool run (thread_fn fn, word iters) {
	word i;

	for (i = 0; i < NTHREADS; i++) {
		done[i] = 0;
		thread_iters = iters;
		if (!thread_spawn(fn, (byte *)&thread_iters, &done[i], 100 + i)) return(false);
	}
	for (i = 0; i < NTHREADS; i++) {
		while (atomic_load(&done[i]) == 0) ;
	}
	return(true);
}

void test_mutex_single (void) {
	struct mutex m;

	check("mutex_init", mutex_init(&m), true);
	check("trylock on a free mutex", mutex_trylock(&m), true);
	check("trylock on a held mutex", mutex_trylock(&m), false);
	mutex_unlock(&m);
	check("trylock after unlock", mutex_trylock(&m), true);
	mutex_unlock(&m);
	mutex_lock(&m);
	check("trylock after lock", mutex_trylock(&m), false);
	mutex_unlock(&m);
	check("mutex_free", mutex_free(&m), true);
}

void test_semaphore_single (void) {
	struct semaphore s;

	check("init rejects initial > max", semaphore_init(&s, 4, 3), false);
	check("init rejects max of 0", semaphore_init(&s, 0, 0), false);
	check("semaphore_init", semaphore_init(&s, 2, 3), true);

	check("trywait 1 of 2", semaphore_trywait(&s), true);
	check("trywait 2 of 2", semaphore_trywait(&s), true);
	check("trywait on empty", semaphore_trywait(&s), false);

	semaphore_post(&s);
	check("count after one post", atomic_load(&s.count), 1);
	check("trywait after post", semaphore_trywait(&s), true);
	check("trywait on empty again", semaphore_trywait(&s), false);

	/* fill to max; one more post would spin forever, so stop here */
	semaphore_post(&s);
	semaphore_post(&s);
	semaphore_post(&s);
	check("count at max", atomic_load(&s.count), 3);
	check("wait 1 of 3", semaphore_trywait(&s), true);
	check("wait 2 of 3", semaphore_trywait(&s), true);
	check("wait 3 of 3", semaphore_trywait(&s), true);
	check("empty after max", semaphore_trywait(&s), false);
	check("semaphore_free", semaphore_free(&s), true);
}

void test_mutex_threads (void) {
	mutex_init(&lock);
	counter = 0;
	check("spawn mutex threads", run(locker, MUTEX_ITERS), true);
	check("counter under mutex", counter, NTHREADS * MUTEX_ITERS);
	check("mutex released at end", mutex_trylock(&lock), true);
	mutex_unlock(&lock);
	mutex_free(&lock);
}

void test_semaphore_threads (void) {
	semaphore_init(&slots, SEM_MAX, SEM_MAX);
	active = 0;
	peak = 0;
	check("spawn semaphore threads", run(limited, SEM_ITERS), true);
	check("never more than SEM_MAX holders", peak <= SEM_MAX, true);
	check("someone held a permit", peak >= 1, true);
	check("no holders left", active, 0);
	check("all permits returned", atomic_load(&slots.count), SEM_MAX);
	semaphore_free(&slots);
	show("peak concurrent holders: ", peak);
}

void main (void) {
	test_mutex_single();
	test_semaphore_single();
	test_mutex_threads();
	test_semaphore_threads();

	show("checks run: ", checks);
	if (fails) print(tstdout, "synctest: FAILED\n");
	else print(tstdout, "synctest: all passed\n");
}
