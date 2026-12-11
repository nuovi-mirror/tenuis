#include "vm.h"
#include "../locks.c"
#include "../arith.c"

static inline __attribute__((always_inline)) void opcode_lshiftrrr (struct vm *vm) {
	rlockmem(vm);
	word r0 = hload(vm, ++vm->pc);
	word r1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	frlockmem(vm);
	word a0 = rload(vm, r0);
	word a1 = rload(vm, r1);
	word result = lshiftw(a0, a1);
	rstore(vm, dst, result);
}

static inline __attribute__((always_inline)) void opcode_lshiftlrr (struct vm *vm) {
	rlockmem(vm);
	word a0 = hload(vm, ++vm->pc);
	word r1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	frlockmem(vm);
	word a1 = rload(vm, r1);
	word result = lshiftw(a0, a1);
	rstore(vm, dst, result);
}

static inline __attribute__((always_inline)) void opcode_lshiftllr (struct vm *vm) {
	rlockmem(vm);
	word a0 = hload(vm, ++vm->pc);
	word a1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	frlockmem(vm);
	word result = lshiftw(a0, a1);
	rstore(vm, dst, result);
}

static inline __attribute__((always_inline)) void opcode_lshifthhr (struct vm *vm) {
	rlockmem(vm);
	word h0 = hload(vm, ++vm->pc);
	word h1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	word a0 = hload(vm, h0);
	word a1 = hload(vm, h1);
	frlockmem(vm);
	word result = lshiftw(a0, a1);
	rstore(vm, dst, result);
}

static inline __attribute__((always_inline)) void opcode_lshifthhh (struct vm *vm) {
	wlockmem(vm);
	word h0 = hload(vm, ++vm->pc);
	word h1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	word a0 = hload(vm, h0);
	word a1 = hload(vm, h1);
	word result = lshiftw(a0, a1);
	hstore(vm, dst, result);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_lshiftlhh (struct vm *vm) {
	wlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word h1 = hload(vm, ++vm->pc);
	word dest = hload(vm, ++vm->pc);
	word num1 = hload(vm, h1);
	word result = lshiftw(num0, num1);
	hstore(vm, dest, result);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_lshiftllh (struct vm *vm) {
	wlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word num1 = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	word result = lshiftw(num0, num1);
	hstore(vm, addr, result);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_lshiftrrh (struct vm *vm) {
	wlockmem(vm);
	word reg0 = hload(vm, ++vm->pc);
	word reg1 = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	word num0 = rload(vm, reg0);
	word num1 = rload(vm, reg1);
	word result = lshiftw(num0, num1);
	hstore(vm, addr, result);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_lshiftlrh (struct vm *vm) {
	wlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word reg0 = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	word num1 = rload(vm, reg0);
	word result = lshiftw(num0, num1);
	hstore(vm, addr, result);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_lshiftlhr (struct vm *vm) {
	rlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	word reg0 = hload(vm, ++vm->pc);
	word num1 = hload(vm, addr);
	frlockmem(vm);
	word result = lshiftw(num0, num1);
	rstore(vm, reg0, result);
}	

static inline __attribute__((always_inline)) void opcode_rshiftrrr (struct vm *vm) {
	rlockmem(vm);
	word r0 = hload(vm, ++vm->pc);
	word r1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	frlockmem(vm);
	word a0 = rload(vm, r0);
	word a1 = rload(vm, r1);
	word result = rshiftw(a0, a1);
	rstore(vm, dst, result);
}

static inline __attribute__((always_inline)) void opcode_rshiftlrr (struct vm *vm) {
	rlockmem(vm);
	word a0 = hload(vm, ++vm->pc);
	word r1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	frlockmem(vm);
	word a1 = rload(vm, r1);
	word result = rshiftw(a0, a1);
	rstore(vm, dst, result);
}

static inline __attribute__((always_inline)) void opcode_rshiftllr (struct vm *vm) {
	rlockmem(vm);
	word a0 = hload(vm, ++vm->pc);
	word a1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	frlockmem(vm);
	word result = rshiftw(a0, a1);
	rstore(vm, dst, result);
}

static inline __attribute__((always_inline)) void opcode_rshifthhr (struct vm *vm) {
	rlockmem(vm);
	word h0 = hload(vm, ++vm->pc);
	word h1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	word a0 = hload(vm, h0);
	word a1 = hload(vm, h1);
	frlockmem(vm);
	word result = rshiftw(a0, a1);
	rstore(vm, dst, result);
}

static inline __attribute__((always_inline)) void opcode_rshifthhh (struct vm *vm) {
	wlockmem(vm);
	word h0 = hload(vm, ++vm->pc);
	word h1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	word a0 = hload(vm, h0);
	word a1 = hload(vm, h1);
	word result = rshiftw(a0, a1);
	hstore(vm, dst, result);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_rshiftlhh (struct vm *vm) {
	wlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word h1 = hload(vm, ++vm->pc);
	word dest = hload(vm, ++vm->pc);
	word num1 = hload(vm, h1);
	word result = rshiftw(num0, num1);
	hstore(vm, dest, result);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_rshiftllh (struct vm *vm) {
	wlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word num1 = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	word result = rshiftw(num0, num1);
	hstore(vm, addr, result);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_rshiftrrh (struct vm *vm) {
	wlockmem(vm);
	word reg0 = hload(vm, ++vm->pc);
	word reg1 = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	word num0 = rload(vm, reg0);
	word num1 = rload(vm, reg1);
	word result = rshiftw(num0, num1);
	hstore(vm, addr, result);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_rshiftlrh (struct vm *vm) {
	wlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word reg0 = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	word num1 = rload(vm, reg0);
	word result = rshiftw(num0, num1);
	hstore(vm, addr, result);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_rshiftlhr (struct vm *vm) {
	rlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	word reg0 = hload(vm, ++vm->pc);
	word num1 = hload(vm, addr);
	frlockmem(vm);
	word result = rshiftw(num0, num1);
	rstore(vm, reg0, result);
}

static inline __attribute__((always_inline)) void opcode_arshiftrrr (struct vm *vm) {
	rlockmem(vm);
	word r0 = hload(vm, ++vm->pc);
	word r1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	frlockmem(vm);
	word a0 = rload(vm, r0);
	word a1 = rload(vm, r1);
	word result = arshiftw(a0, a1);
	rstore(vm, dst, result);
}

static inline __attribute__((always_inline)) void opcode_arshiftlrr (struct vm *vm) {
	rlockmem(vm);
	word a0 = hload(vm, ++vm->pc);
	word r1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	frlockmem(vm);
	word a1 = rload(vm, r1);
	word result = arshiftw(a0, a1);
	rstore(vm, dst, result);
}

static inline __attribute__((always_inline)) void opcode_arshiftllr (struct vm *vm) {
	rlockmem(vm);
	word a0 = hload(vm, ++vm->pc);
	word a1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	frlockmem(vm);
	word result = arshiftw(a0, a1);
	rstore(vm, dst, result);
}

static inline __attribute__((always_inline)) void opcode_arshifthhr (struct vm *vm) {
	rlockmem(vm);
	word h0 = hload(vm, ++vm->pc);
	word h1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	word a0 = hload(vm, h0);
	word a1 = hload(vm, h1);
	frlockmem(vm);
	word result = arshiftw(a0, a1);
	rstore(vm, dst, result);
}

static inline __attribute__((always_inline)) void opcode_arshifthhh (struct vm *vm) {
	wlockmem(vm);
	word h0 = hload(vm, ++vm->pc);
	word h1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	word a0 = hload(vm, h0);
	word a1 = hload(vm, h1);
	word result = arshiftw(a0, a1);
	hstore(vm, dst, result);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_arshiftlhh (struct vm *vm) {
	wlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word h1 = hload(vm, ++vm->pc);
	word dest = hload(vm, ++vm->pc);
	word num1 = hload(vm, h1);
	word result = arshiftw(num0, num1);
	hstore(vm, dest, result);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_arshiftllh (struct vm *vm) {
	wlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word num1 = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	word result = arshiftw(num0, num1);
	hstore(vm, addr, result);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_arshiftrrh (struct vm *vm) {
	wlockmem(vm);
	word reg0 = hload(vm, ++vm->pc);
	word reg1 = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	word num0 = rload(vm, reg0);
	word num1 = rload(vm, reg1);
	word result = arshiftw(num0, num1);
	hstore(vm, addr, result);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_arshiftlrh (struct vm *vm) {
	wlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word reg0 = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	word num1 = rload(vm, reg0);
	word result = arshiftw(num0, num1);
	hstore(vm, addr, result);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_arshiftlhr (struct vm *vm) {
	rlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	word reg0 = hload(vm, ++vm->pc);
	word num1 = hload(vm, addr);
	frlockmem(vm);
	word result = arshiftw(num0, num1);
	rstore(vm, reg0, result);
}
