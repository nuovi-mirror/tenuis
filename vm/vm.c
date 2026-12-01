#include "vm.h"

void interpret (struct vm *vm) {
	for (;;) {
		if (setjmp(vm->jb) == 0) {
			if (vm->multi == 0) interpret_single(vm);
			else interpret_multi(vm);
			return;
		}
		/* a fault was delivered; go round again at the handler */
	}
}
