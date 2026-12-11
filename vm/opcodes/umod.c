#include "vm.h"
#include "../locks.c"
#include "../arith.c"

/* modzero() is in mod.c */

static inline __attribute__((always_inline)) void opcode_umodrrr (struct vm *vm) {
	rlockmem(vm);
	word reg0 = hload(vm, ++vm->pc);
	word reg1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	frlockmem(vm);
	if (rload(vm, reg1) == 0) { modzero(vm); return; }
	word res = umodw(rload(vm, reg0), rload(vm, reg1));
	rstore(vm, dst, res);
}

static inline __attribute__((always_inline)) void opcode_umodllr (struct vm *vm) {
	rlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word num1 = hload(vm, ++vm->pc);
	word reg = hload(vm, ++vm->pc);
	frlockmem(vm);
	if (num1 == 0) { modzero(vm); return; }
	word res = umodw(num0, num1);
	rstore(vm, reg, res);
}

static inline __attribute__((always_inline)) void opcode_umodlrr (struct vm *vm) {
	rlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word reg0 = hload(vm, ++vm->pc);
	word reg = hload(vm, ++vm->pc);
	frlockmem(vm);
	word num1 = rload(vm, reg0);
	if (num1 == 0) { modzero(vm); return; }
	word res = umodw(num0, num1);
	rstore(vm, reg, res);
}

static inline __attribute__((always_inline)) void opcode_umodllh (struct vm *vm) {
	wlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word num1 = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	if (num1 == 0) { modzero(vm); return; }
	word res = umodw(num0, num1);
	hstore(vm, addr, res);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_umodlhh (struct vm *vm) {
	wlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word addr0 = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	word num1 = hload(vm, addr0);
	if (num1 == 0) { modzero(vm); return; }
	word res = umodw(num0, num1);
	hstore(vm, addr, res);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_umodhhh (struct vm *vm) {
	wlockmem(vm);
	word addr0 = hload(vm, ++vm->pc);
	word addr1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	word num0 = hload(vm, addr0);
	word num1 = hload(vm, addr1);
	if (num1 == 0) { modzero(vm); return; }
	word res = umodw(num0, num1);
	hstore(vm, dst, res);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_umodhhr (struct vm *vm) {
	rlockmem(vm);
	word addr0 = hload(vm, ++vm->pc);
	word addr1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	word num0 = hload(vm, addr0);
	word num1 = hload(vm, addr1);
	frlockmem(vm);
	if (num1 == 0) { modzero(vm); return; }
	word res = umodw(num0, num1);
	rstore(vm, dst, res);
}

static inline __attribute__((always_inline)) void opcode_umodrrh (struct vm *vm) {
	wlockmem(vm);
	word reg0 = hload(vm, ++vm->pc);
	word reg1 = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	word num0 = rload(vm, reg0);
	word num1 = rload(vm, reg1);
	if (num1 == 0) { modzero(vm); return; }
	word result = umodw(num0, num1);
	hstore(vm, addr, result);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_umodlhr (struct vm *vm) {
	rlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word addr0 = hload(vm, ++vm->pc);
	word dest = hload(vm, ++vm->pc);
	word num1 = hload(vm, addr0);
	frlockmem(vm);
	if (num1 == 0) { modzero(vm); return; }
	word result = umodw(num0, num1);
	rstore(vm, dest, result);
}

static inline __attribute__((always_inline)) void opcode_umodlrh (struct vm *vm) {
	wlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word reg0 = hload(vm, ++vm->pc);
	word dest = hload(vm, ++vm->pc);
	word num1 = rload(vm, reg0);
	if (num1 == 0) { modzero(vm); return; }
	word result = umodw(num0, num1);
	hstore(vm, dest, result);
	fwlockmem(vm);
}
