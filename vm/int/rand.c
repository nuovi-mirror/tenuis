#include "vm.h"
#include "../locks.c"
#include <unistd.h>

void int_rand (struct vm *vm) {
	wlockmem(vm);
	word base = rload(vm, 0);
	word len = rload(vm, 1);

	for (word i = 0; i < len; i++) {
		word tmp;
		getentropy((char *)&tmp, sizeof(tmp));
		hstore(vm, base++, tmp);
	}

	fwlockmem(vm);
}
