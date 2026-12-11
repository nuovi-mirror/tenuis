#include "vm.h"
#include "../locks.c"

static inline __attribute__((always_inline)) void opcode_mulrrr (struct vm *vm) {
	rlockmem(vm);
	word reg0 = hload(vm, ++vm->pc);
	word reg1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	frlockmem(vm);
	word res = rload(vm, reg0) * rload(vm, reg1);
	rstore(vm, dst, res);
}

static inline __attribute__((always_inline)) void opcode_mulllr (struct vm *vm) {
	rlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word num1 = hload(vm, ++vm->pc);
	word reg = hload(vm, ++vm->pc);
	frlockmem(vm);
	word res = num0 * num1;
	rstore(vm, reg, res);
}

static inline __attribute__((always_inline)) void opcode_mullrr (struct vm *vm) {
	rlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word reg0 = hload(vm, ++vm->pc);
	word reg = hload(vm, ++vm->pc);
	frlockmem(vm);
	word num1 = rload(vm, reg0);
	word res = num0 * num1;
	rstore(vm, reg, res);
}

static inline __attribute__((always_inline)) void opcode_mulllh (struct vm *vm) {
	wlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word num1 = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	word res = num0 * num1;
	hstore(vm, addr, res);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_mullhh (struct vm *vm) {
	wlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word addr0 = hload(vm, ++vm->pc);	
	word addr = hload(vm, ++vm->pc);
	word num1 = hload(vm, addr0);
	word res = num0 * num1;
	hstore(vm, addr, res);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_mulhhh (struct vm *vm) {
	wlockmem(vm);
	word addr0 = hload(vm, ++vm->pc);
	word addr1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	word num0 = hload(vm, addr0);
	word num1 = hload(vm, addr1);
	word res = num0 * num1;
	hstore(vm, dst, res);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_mulhhr (struct vm *vm) {
	rlockmem(vm);
	word addr0 = hload(vm, ++vm->pc);
	word addr1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	word num0 = hload(vm, addr0);
	word num1 = hload(vm, addr1);
	frlockmem(vm);
	word res = num0 * num1;
	rstore(vm, dst, res);
}

static inline __attribute__((always_inline)) void opcode_mulrrh (struct vm *vm) {
	wlockmem(vm);
	word reg0 = hload(vm, ++vm->pc);
	word reg1 = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	word num0 = rload(vm, reg0);
	word num1 = rload(vm, reg1);
	word result = num0 * num1;
	hstore(vm, addr, result);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_mullhr (struct vm *vm) {
	rlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word addr0 = hload(vm, ++vm->pc);
	word dest = hload(vm, ++vm->pc);
	word num1 = hload(vm, addr0);
	frlockmem(vm);
	word result = num0 * num1;
	rstore(vm, dest, result);
}

static inline __attribute__((always_inline)) void opcode_mullrh (struct vm *vm) {
	wlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word reg0 = hload(vm, ++vm->pc);
	word dest = hload(vm, ++vm->pc);
	word num1 = rload(vm, reg0);
	word result = num0 * num1;
	hstore(vm, dest, result);
	fwlockmem(vm);
}
