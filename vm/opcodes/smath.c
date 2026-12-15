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
	word addr = xlate(vm, hload(vm, ++vm->pc));
	checkaddr(vm, addr);
	checkpermp(vm, addr, 1, VMPERM_R);
	checkpermp(vm, addr, 1, VMPERM_W);
	/* a host atomic, so a concurrent casrrr and co. cannot be lost */
	__atomic_fetch_sub(&vm->heap[addr], 1, __ATOMIC_SEQ_CST);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_inch (struct vm *vm) {
	wlockmem(vm);
	word addr = xlate(vm, hload(vm, ++vm->pc));
	checkaddr(vm, addr);
	checkpermp(vm, addr, 1, VMPERM_R);
	checkpermp(vm, addr, 1, VMPERM_W);
	/* a host atomic, so a concurrent casrrr and co. cannot be lost */
	__atomic_fetch_add(&vm->heap[addr], 1, __ATOMIC_SEQ_CST);
	fwlockmem(vm);
}
