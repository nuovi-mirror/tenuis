#include "vm.h"
#include "../locks.c"

static inline __attribute__((always_inline)) void opcode_decr (struct vm *vm) {
	rlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	frlockmem(vm);
	word value = rload(vm, reg);
	rstore(vm, reg, value - 1);
}

static inline __attribute__((always_inline)) void opcode_incr (struct vm *vm) {
	rlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	frlockmem(vm);
	word value = rload(vm, reg);
	rstore(vm, reg, value + 1);
}

static inline __attribute__((always_inline)) void opcode_dech (struct vm *vm) {
	wlockmem(vm);
	word addr = hload(vm, ++vm->pc);
	word value = hload(vm, addr);
	hstore(vm, addr, value - 1);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_inch (struct vm *vm) {
	wlockmem(vm);
	word addr = hload(vm, ++vm->pc);
	word value = hload(vm, addr);
	hstore(vm, addr, value + 1);
	fwlockmem(vm);
}
