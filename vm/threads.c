#include "vm.h"
#include "vmthreads.h"
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

void *vmtnew_t (void *arg) {
	struct vmtarg *argst = (struct vmtarg *)arg;
	struct vm *vm = (struct vm *)argst->vm;
	struct vm *tvm = (struct vm *)malloc(sizeof(struct vm));

	memcpy(tvm, vm, sizeof(struct vm));

	tvm->intimer = 0;		/* nor the parent's timer handler state */
	timers_init(&tvm->timers);	/* don't inherit the parent's */
	mm_adopt(tvm, argst->mm);	/* the struct copy shares the parent's maps; these are its own */
	tvm->pc = argst->pc;
	tvm->registers[63] = argst->sp;

	/* the copied exit buffer points into the parent's stack, so a fault or
	 * halt here needs its own landing pad */
	if (setjmp(tvm->exit) != 0)
		exit(tvm->error == VMERRFATAL ? EXIT_FAILURE : EXIT_SUCCESS);
	interpret(tvm);
	mm_free(tvm);
	return NULL;
}

void vmtnew (struct vm *vm, word sp, word pc) {
	struct vmtarg *args = malloc(sizeof(struct vmtarg));
	pthread_t thread;

	args->pc = pc;
	args->sp = sp;
	args->vm = vm;

	args->mm = mm_snapshot(&vm->mm);
	if (args->mm == NULL) {
		vm->registers[0] = 1;
		free(args);
		return;
	}

	if (pthread_create(&thread, NULL, &vmtnew_t, args) != 0) {
		vm->registers[0] = 1;
		free(args->mm->cur.ext);
		for (int i = 0; i < VMNMEMMAPS; i++) {
			if (args->mm->saved[i] == NULL) continue;
			free(args->mm->saved[i]->ext);
			free(args->mm->saved[i]);
		}
		free(args->mm);
		free(args);
		return;
	}
	
	if (pthread_detach(thread) != 0) {
		vm->registers[0] = 2;

		if (pthread_join(thread, NULL) != 0) {
			vm->registers[0] = 3;
		}
	}
}
