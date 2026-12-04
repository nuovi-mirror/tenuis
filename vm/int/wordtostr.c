#include "vm.h"
#include "../locks.c"
#include "nums.h"

void int_wordtostr (struct vm *vm) {
	wlockmem(vm);
	word num = rload(vm, 0);
	word base = rload(vm, 1);
	word len = rload(vm, 2);

	byte buffer[32];
	word strlen = wordtostr(buffer, sizeof(buffer), num);
	word words = (strlen + 1 + 3) / 4;

	if (words > len) {
		rstore(vm, 0, 0);
		return;
	}

	for (word i = 0; i <= strlen; i++) {
		word byte_addr = base + (i / 4);
		word shift = 24 - ((i % 4) * 8);

		word cur = hload(vm, byte_addr);
		cur &= ~((word)0xFF << shift);
		cur |= (word)buffer[i] << shift;
		hstore(vm, byte_addr, cur);

	}

	rstore(vm, 0, words);
	fwlockmem(vm);
}
