#include <stdlib.h>
#include "vm.h"
#include "results.h"
#include "../locks.c"

/* r0 = word address of {byte address, byte length} pairs, r1 = count.
 * copies every buffer out for the host, then halts */
void int_exitr (struct vm *vm) {
	word base = rload(vm, 0), count = rload(vm, 1);
	struct tenuis_results *res = vm->results;
	const char *why = "Too many results!";

	pthread_mutex_lock(&res->lock);
	results_clear(res);
	pthread_mutex_unlock(&res->lock);
	if (count > VMMAXRESULTS) goto bad;

	rlockmem(vm);
	for (word i = 0; i < count; i++) {
		word data = hload(vm, base + i * 2);
		word len = hload(vm, base + i * 2 + 1);
		why = "Results too large!";
		if (len > VMMAXRESULTBYTES) goto badlocked;

		/* read before taking the results lock: a fault must not leave it held */
		for (word j = 0; j < len; j += 4096) (void)breads(vm, data + j);
		if (len != 0) (void)breads(vm, data + len - 1);

		unsigned char *copy = malloc(len ? len : 1);
		if (copy == NULL) goto badlocked;
		for (word j = 0; j < len; j++) copy[j] = breads(vm, data + j);

		pthread_mutex_lock(&res->lock);
		int fits = res->count < VMMAXRESULTS && len <= VMMAXRESULTBYTES - res->total;
		if (fits) {
			res->data[res->count] = copy;
			res->len[res->count++] = len;
			res->total += len;
		}
		pthread_mutex_unlock(&res->lock);
		if (!fits) { free(copy); goto badlocked; }
	}
	frlockmem(vm);

	vm->halted = 1;
	longjmp(vm->exit, 0);

badlocked:
	frlockmem(vm);
bad:
	vm->error = VMERRFATAL;
	vm->errcode = VMERRCODEMALFORMEDINPUT;
	vm->errmsg = why;
	error(vm);
}
