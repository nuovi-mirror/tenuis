#include "vm.h"
#include "../locks.c"
#include <stdio.h>

void int_printstderrb (struct vm *vm) {
	rlockmem(vm);
	word base = rload(vm, 0);
	word len = rload(vm, 1);
	word n = 0;

	for (word i = 0; i < len; i++) {
		char c = (char)bread(vm, (base + n) / 4, (base + n) & 3u);
		vmprint(vm, vmstderr, "%c", c);
		n++;
	}

	frlockmem(vm);
}
