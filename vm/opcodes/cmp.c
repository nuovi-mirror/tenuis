#include "vm.h"
#include "../locks.c"

/* cmp(reg, reg) -> reg */
static inline __attribute__((always_inline)) void opcode_cmprrr (struct vm *vm) {
	rlockmem(vm);
	word r0 = hload(vm, ++vm->pc);
	word r1 = hload(vm, ++vm->pc);
	word rd = hload(vm, ++vm->pc);
	frlockmem(vm);
	word res;
	wordcmp(rload(vm, r0), rload(vm, r1), &res);
	rstore(vm, rd, res);
}

/* unsigned cmp(reg, reg) -> reg */
static inline __attribute__((always_inline)) void opcode_ucmprrr (struct vm *vm) {
	rlockmem(vm);
	word r0 = hload(vm, ++vm->pc);
	word r1 = hload(vm, ++vm->pc);
	word rd = hload(vm, ++vm->pc);
	frlockmem(vm);
	word res;
	uwordcmp(rload(vm, r0), rload(vm, r1), &res);
	rstore(vm, rd, res);
}
