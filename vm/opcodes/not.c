#include "vm.h"
#include "../locks.c"

static inline __attribute__((always_inline)) void opcode_notrr (struct vm *vm) {
	rlockmem(vm);
	word reg0 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	frlockmem(vm);
	word res = (~rload(vm, reg0));
	rstore(vm, dst, res);
}

static inline __attribute__((always_inline)) void opcode_notlr (struct vm *vm) {
	rlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word reg = hload(vm, ++vm->pc);
	frlockmem(vm);
	word res = (~num0);
	rstore(vm, reg, res);
}

static inline __attribute__((always_inline)) void opcode_notlh (struct vm *vm) {
	wlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	word res = (~num0);
	hstore(vm, addr, res);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_nothh (struct vm *vm) {
	wlockmem(vm);
	word addr0 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	word num0 = hload(vm, addr0);
	word res = (~num0);
	hstore(vm, dst, res);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_nothr (struct vm *vm) {
	rlockmem(vm);
	word addr0 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	word num0 = hload(vm, addr0);
	frlockmem(vm);
	word res = (~num0);
	rstore(vm, dst, res);
}

static inline __attribute__((always_inline)) void opcode_notrh (struct vm *vm) {
	wlockmem(vm);
	word reg0 = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	word num0 = rload(vm, reg0);
	word result = (~num0);
	hstore(vm, addr, result);
	fwlockmem(vm);
}
