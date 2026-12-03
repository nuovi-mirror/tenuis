#include "vm.h"
#include <stdio.h>

void int_printb (struct vm *vm) {
	word base = vm->registers[0];
	word len = vm->registers[1];
	word n = 0;

	for (word i = 0; i < len; i++) {
		char c = (char)bread(vm, (base + n) / 4, (base + n) & 3u);
		putchar(c);
		n++;
	}
}
