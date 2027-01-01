#include <libt/stdio.h>
#include <libt/numbers.h>
#include <libt/atomics.h>
#include <libt/threads.h>

#define NTHREADS 4
#define ITERS 500

word counter;
word finished[NTHREADS];
word thread_iters;	/* every thread reads its iteration count here */

void worker (byte *arg) {
	word iters_in = *(word *)arg;
	word i;

	for (i = 0; i < iters_in; i++) atomic_add(&counter, 1);
}

void main (void) {
	word i, ok = 1;
	byte b[32];

	for (i = 0; i < NTHREADS; i++) {
		finished[i] = 0;
		thread_iters = ITERS;
		if (!thread_spawn(worker, (byte *)&thread_iters, &finished[i], 100 + i)) {
			print(tstdout, "threads: spawn failed\n");
			return;
		}
	}

	/* wait for each thread's set word to take its value */
	for (i = 0; i < NTHREADS; i++) {
		while (atomic_load(&finished[i]) == 0) ;
		if (finished[i] != 100 + i) ok = 0;
	}

	if (counter != NTHREADS * ITERS) {
		ok = 0;
		wordtostr(b, 32, counter);
		print(tstdout, "threads: counter is "); print(tstdout, b); print(tstdout, "\n");
	}

	if (ok) print(tstdout, "threads: all passed\n");
	else print(tstdout, "threads: FAILED\n");
}
