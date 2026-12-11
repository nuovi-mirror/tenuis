#include "vm.h"
#include "../locks.c"

/* double reg + double reg -> double reg */
static inline __attribute__((always_inline)) void opcode_dwaddddd (struct vm *vm) {
	rlockmem(vm);
	word r0 = hload(vm, ++vm->pc);
	word r1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	frlockmem(vm);
	dword a0 = dload(vm, r0);
	dword a1 = dload(vm, r1);
	dstore(vm, dst, a0 + a1);
}

/* inline + double reg -> double reg */
static inline __attribute__((always_inline)) void opcode_dwaddldd (struct vm *vm) {
	rlockmem(vm);
	word hi = hload(vm, ++vm->pc);
	word lo = hload(vm, ++vm->pc);
	word r1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	frlockmem(vm);
	dword a0 = ((dword)hi << 32) | lo;
	dword a1 = dload(vm, r1);
	dstore(vm, dst, a0 + a1);
}

/* inline + inline -> double reg */
static inline __attribute__((always_inline)) void opcode_dwaddlld (struct vm *vm) {
	rlockmem(vm);
	word hi0 = hload(vm, ++vm->pc);
	word lo0 = hload(vm, ++vm->pc);
	word hi1 = hload(vm, ++vm->pc);
	word lo1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	frlockmem(vm);
	dword a0 = ((dword)hi0 << 32) | lo0;
	dword a1 = ((dword)hi1 << 32) | lo1;
	dstore(vm, dst, a0 + a1);
}
