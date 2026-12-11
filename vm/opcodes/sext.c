#include "vm.h"
#include "../locks.c"
#include "../arith.c"

/* low byte of a register -> register: sign extended */
static inline __attribute__((always_inline)) void opcode_sextbrr (struct vm *vm) {
	rlockmem(vm);
	word reg0 = hload(vm, ++vm->pc);
	word reg1 = hload(vm, ++vm->pc);
	frlockmem(vm);
	rstore(vm, reg1, sextb(rload(vm, reg0)));
}

/* word register -> double register: sign extended */
static inline __attribute__((always_inline)) void opcode_sextrd (struct vm *vm) {
	rlockmem(vm);
	word reg0 = hload(vm, ++vm->pc);
	word reg1 = hload(vm, ++vm->pc);
	frlockmem(vm);
	dstore(vm, reg1, sextw(rload(vm, reg0)));
}
