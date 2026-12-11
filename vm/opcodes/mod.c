#include "vm.h"
#include "../locks.c"
#include "../arith.c"

static inline __attribute__((always_inline)) void modzero (struct vm *vm) {
	vm->error = VMERRFATAL;
	vm->errcode = VMERRCODEMODZERO;
	vm->errmsg = "Modulo by zero!";
	error(vm);
}

static inline __attribute__((always_inline)) void opcode_modrrr (struct vm *vm) {
	rlockmem(vm);
	word reg0 = hload(vm, ++vm->pc);
	word reg1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	frlockmem(vm);
	if (rload(vm, reg1) == 0) { modzero(vm); return; }
	word res = smodw(rload(vm, reg0), rload(vm, reg1));
	rstore(vm, dst, res);
}

static inline __attribute__((always_inline)) void opcode_modllr (struct vm *vm) {
	rlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word num1 = hload(vm, ++vm->pc);
	word reg = hload(vm, ++vm->pc);
	frlockmem(vm);
	if (num1 == 0) { modzero(vm); return; }
	word res = smodw(num0, num1);
	rstore(vm, reg, res);
}

static inline __attribute__((always_inline)) void opcode_modlrr (struct vm *vm) {
	rlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word reg0 = hload(vm, ++vm->pc);
	word reg = hload(vm, ++vm->pc);
	frlockmem(vm);
	word num1 = rload(vm, reg0);
	if (num1 == 0) { modzero(vm); return; }
	word res = smodw(num0, num1);
	rstore(vm, reg, res);
}

static inline __attribute__((always_inline)) void opcode_modllh (struct vm *vm) {
	wlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word num1 = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	if (num1 == 0) { modzero(vm); return; }
	word res = smodw(num0, num1);
	hstore(vm, addr, res);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_modlhh (struct vm *vm) {
	wlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word addr0 = hload(vm, ++vm->pc);	
	word addr = hload(vm, ++vm->pc);
	word num1 = hload(vm, addr0);
	if (num1 == 0) { modzero(vm); return; }
	word res = smodw(num0, num1);
	hstore(vm, addr, res);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_modhhh (struct vm *vm) {
	wlockmem(vm);
	word addr0 = hload(vm, ++vm->pc);
	word addr1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	word num0 = hload(vm, addr0);
	word num1 = hload(vm, addr1);
	if (num1 == 0) { modzero(vm); return; }
	word res = smodw(num0, num1);
	hstore(vm, dst, res);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_modhhr (struct vm *vm) {
	rlockmem(vm);
	word addr0 = hload(vm, ++vm->pc);
	word addr1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	word num0 = hload(vm, addr0);
	word num1 = hload(vm, addr1);
	frlockmem(vm);
	if (num1 == 0) { modzero(vm); return; }
	word res = smodw(num0, num1);
	rstore(vm, dst, res);
}

static inline __attribute__((always_inline)) void opcode_modrrh (struct vm *vm) {
	wlockmem(vm);
	word reg0 = hload(vm, ++vm->pc);
	word reg1 = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	word num0 = rload(vm, reg0);
	word num1 = rload(vm, reg1);
	if (num1 == 0) { modzero(vm); return; }
	word result = smodw(num0, num1);
	hstore(vm, addr, result);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_modlhr (struct vm *vm) {
	rlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word addr0 = hload(vm, ++vm->pc);
	word dest = hload(vm, ++vm->pc);
	word num1 = hload(vm, addr0);
	frlockmem(vm);
	if (num1 == 0) { modzero(vm); return; }
	word result = smodw(num0, num1);
	rstore(vm, dest, result);
}

static inline __attribute__((always_inline)) void opcode_modlrh (struct vm *vm) {
	wlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word reg0 = hload(vm, ++vm->pc);
	word dest = hload(vm, ++vm->pc);
	word num1 = rload(vm, reg0);
	if (num1 == 0) { modzero(vm); return; }
	word result = smodw(num0, num1);
	hstore(vm, dest, result);
	fwlockmem(vm);
}
