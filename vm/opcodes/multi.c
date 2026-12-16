#include "vm.h"
#include "../locks.c"
#include "vmthreads.h"

#include <stdio.h>

/* spawn thread; sp in reg, pc inline */
static inline __attribute__((always_inline)) void opcode_spawnrl (struct vm *vm) {
	rlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	frlockmem(vm);
	word sp = rload(vm, reg);
	vmtnew(vm, sp, addr);
}

/* spawn thread; sp in reg, pc in reg */
static inline __attribute__((always_inline)) void opcode_spawnrr (struct vm *vm) {
	rlockmem(vm);
	word spp = hload(vm, ++vm->pc);	
	word pcp = hload(vm, ++vm->pc);
	frlockmem(vm);
	word sp = rload(vm, spp);
	word pc = rload(vm, pcp);
	vmtnew(vm, sp, pc);
}

/* spawn thread; sp inline, pc inline */
static inline __attribute__((always_inline)) void opcode_spawnll (struct vm *vm) {
	rlockmem(vm);
	word sp = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	frlockmem(vm);
	vmtnew(vm, sp, addr);
}

/* stop the thread */
static inline __attribute__((always_inline)) void opcode_stop (struct vm *vm) {
	vm->kill = 1;
	/* the interpreter loop returns once pc is past the end of the code */
	vm->pc = vm->codesize;
}
