#include "vm.h"
#include "../locks.c"

/* stack on entry, top first: duration in ms, id, handler address.
 * leaves a status on the stack: 0 started, 1 bad address or no free slot */
void int_timer (struct vm *vm) {
	wlockmem(vm);
	word sp = spload(vm);
	word duration = hload(vm, sp);
	word id = hload(vm, sp - 1);
	word handler = hload(vm, sp - 2);
	sp -= 2;

	word status = 1;
	if (handler < vm->codesize &&
	    timer_start(&vm->timers, id, duration, handler, VM_USER(vm), timer_now()) == 0)
		status = 0;

	hstore(vm, sp, status);
	spstore(vm, sp);
	fwlockmem(vm);
}
