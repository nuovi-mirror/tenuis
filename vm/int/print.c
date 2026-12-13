#include "vm.h"
#include "../locks.c"
#include <stdio.h>

void int_print (struct vm *vm) {
	rlockmem(vm);
	word base = rload(vm, 0);
	word len = rload(vm, 1);

	for (word i = 0; i < len; i++) {
		word value = hload(vm, base++);
		vmprint(vm, vmstdout, "%c%c%c%c", 
			(value >> 24) & 0xFF,
			(value >> 16) & 0xFF,
			(value >> 8) & 0xFF,
			value & 0xFF
		);
	}
	frlockmem(vm);
}	
