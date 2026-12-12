#include "vm.h"
#include "../locks.c"

/* push(reg) */
static inline __attribute__((always_inline)) void opcode_pushr (struct vm *vm) {
	wlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	word value = rload(vm, reg);
	word addr = spload(vm) + 1;
	spstore(vm, addr);
	hstore(vm, addr, value);
	fwlockmem(vm);
}

/* push(inline) */
static inline __attribute__((always_inline)) void opcode_pushl (struct vm *vm) {
	wlockmem(vm);
	word value = hload(vm, ++vm->pc);
	word addr = spload(vm) + 1;
	spstore(vm, addr);
	hstore(vm, addr, value);
	fwlockmem(vm);
}

/* push(mem) */
static inline __attribute__((always_inline)) void opcode_pushh (struct vm *vm) {
	wlockmem(vm);
	word saddr = hload(vm, ++vm->pc);
	word addr = spload(vm) + 1;
	spstore(vm, addr);
	word value = hload(vm, saddr);
	hstore(vm, addr, value);
	fwlockmem(vm);
}

/* pop() -> reg */
static inline __attribute__((always_inline)) void opcode_popr (struct vm *vm) {
	rlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	word addr = spload(vm);
	spstore(vm, addr - 1);
	rstore(vm, reg, hload(vm, addr));
	frlockmem(vm);
}

/* pop() -> mem */
static inline __attribute__((always_inline)) void opcode_poph (struct vm *vm) {
	wlockmem(vm);
	word saddr = hload(vm, ++vm->pc);
	word addr = spload(vm);
	spstore(vm, addr - 1);
	hstore(vm, saddr, hload(vm, addr));
	fwlockmem(vm);
}
