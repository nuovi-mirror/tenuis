#include "vm.h"
#include "../locks.c"

/* reg - reg -> reg */
static inline __attribute__((always_inline)) void opcode_subrrr (struct vm *vm) {
	rlockmem(vm);
	word r0 = hload(vm, ++vm->pc);
	word r1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	frlockmem(vm);
	word a0 = rload(vm, r0);
	word a1 = rload(vm, r1);
	word result = a0 - a1;
	rstore(vm, dst, result);
}

/* inline - reg -> reg */
static inline __attribute__((always_inline)) void opcode_sublrr (struct vm *vm) {
	rlockmem(vm);
	word a0 = hload(vm, ++vm->pc);
	word r1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	frlockmem(vm);
	word a1 = rload(vm, r1);
	word result = a0 - a1;
	rstore(vm, dst, result);
}

/* inline - inline -> reg */
static inline __attribute__((always_inline)) void opcode_subllr (struct vm *vm) {
	rlockmem(vm);
	word a0 = hload(vm, ++vm->pc);
	word a1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	frlockmem(vm);
	word result = a0 - a1;
	rstore(vm, dst, result);
}

/* mem - mem -> reg */
static inline __attribute__((always_inline)) void opcode_subhhr (struct vm *vm) {
	rlockmem(vm);
	word h0 = hload(vm, ++vm->pc);
	word h1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	word a0 = hload(vm, h0);
	word a1 = hload(vm, h1);
	frlockmem(vm);
	word result = a0 - a1;
	rstore(vm, dst, result);
}

/* mem - mem -> mem */
static inline __attribute__((always_inline)) void opcode_subhhh (struct vm *vm) {
	wlockmem(vm);
	word h0 = hload(vm, ++vm->pc);
	word h1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	word a0 = hload(vm, h0);
	word a1 = hload(vm, h1);
	word result = a0 - a1;
	hstore(vm, dst, result);
	fwlockmem(vm);
}

/* inline - inline -> heap */
static inline __attribute__((always_inline)) void opcode_subllh (struct vm *vm) {
	wlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word num1 = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	word result = num0 - num1;
	hstore(vm, addr, result);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_subrrh (struct vm *vm) {
	wlockmem(vm);
	word reg0 = hload(vm, ++vm->pc);
	word reg1 = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	word num0 = rload(vm, reg0);
	word num1 = rload(vm, reg1);
	word result = num0 - num1;
	hstore(vm, addr, result);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_sublhh (struct vm *vm) {
	wlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word addr0 = hload(vm, ++vm->pc);
	word dest = hload(vm, ++vm->pc);
	word num1 = hload(vm, addr0);
	word result = num0 - num1;
	hstore(vm, dest, result);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_sublhr (struct vm *vm) {
	rlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word addr0 = hload(vm, ++vm->pc);
	word reg0 = hload(vm, ++vm->pc);
	word num1 = hload(vm, addr0);
	frlockmem(vm);
	word result = num0 - num1;
	rstore(vm, reg0, result);
}

static inline __attribute__((always_inline)) void opcode_sublrh (struct vm *vm) {
	wlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word reg0 = hload(vm, ++vm->pc);
	word addr0 = hload(vm, ++vm->pc);
	word num1 = rload(vm, reg0);
	word result = num0 - num1;
	hstore(vm, addr0, result);
	fwlockmem(vm);
}
