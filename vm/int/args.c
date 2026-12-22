#include <string.h>
#include "vm.h"
#include "../locks.c"

/* r0 = index, r1 = buffer (word address), r2 = capacity in words.
 * returns r0 = words needed, or all ones if there is no such argument.
 * nothing is written if the buffer is too small */
void int_args (struct vm *vm) {
	word i = rload(vm, 0);
	word base = rload(vm, 1);
	word cap = rload(vm, 2);

	if (i >= vm->nargs) {
		rstore(vm, 0, 0xFFFFFFFFu);
		return;
	}

	const char *arg = vm->args[i];
	size_t len = strlen(arg);
	word need = len / 4 + 1;	/* includes the NUL */

	if (need <= cap) {
		wlockmem(vm);
		for (word w = 0; w < need; w++) {
			word value = 0;
			for (unsigned int b = 0; b < 4; b++) {
				size_t p = (size_t)w * 4 + b;
				if (p < len) value |= (word)(byte)arg[p] << ((3 - b) * 8);
			}
			hstore(vm, base + w, value);
		}
		fwlockmem(vm);
	}
	rstore(vm, 0, need);
}
