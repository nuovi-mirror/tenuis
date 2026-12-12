#include <stdio.h>
#include <stdlib.h>
#include "vm.h"
#include "../locks.c"

/* NOP */
static inline __attribute__((always_inline)) void opcode_nop (struct vm *vm) {
	(void)vm;
}

/* HALT */
static inline __attribute__((always_inline)) void opcode_halt (struct vm *vm) {
	vm->halted = 1;
	exit(0);
}

/* return from fault handler */
static inline __attribute__((always_inline)) void opcode_iret (struct vm *vm) {
	word sp = rload(vm, 63);

	if (!vm->infault || sp >= vm->heapsize) {
		vm->error = VMERRFATAL;
		vm->errcode = VMERRCODEMALFORMEDINPUT;
		vm->errmsg = "iret outside a fault handler!";
		error(vm);
		return;
	}

	vm->pc = hload(vm, sp) - 1;	/* NEXT() adds one back */
	rstore(vm, 63, sp - 1);
	vm->infault = 0;
}

/* special; used to mark the end of a table */
static inline __attribute__((always_inline)) void opcode___end (struct vm *vm) {
	(void)vm;
}

/* print family */

/* register -> stdout */
static inline __attribute__((always_inline)) void opcode_printr (struct vm *vm) {
	rlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	frlockmem(vm);
	word value = rload(vm, reg);
	printf("%c%c%c%c", 
		(value >> 24) & 0xFF,
		(value >> 16) & 0xFF,
		(value >> 8) & 0xFF,
		value & 0xFF
	);
}

/* heap -> stdout */
static inline __attribute__((always_inline)) void opcode_printh (struct vm *vm) {
	rlockmem(vm);
	word addr = hload(vm, ++vm->pc);
	word value = hload(vm, addr);
	frlockmem(vm);
	printf("%c%c%c%c", 
		(value >> 24) & 0xFF,
		(value >> 16) & 0xFF,
		(value >> 8) & 0xFF,
		value & 0xFF
	);
}

/* inline -> stdout */
static inline __attribute__((always_inline)) void opcode_printl (struct vm *vm) {
	rlockmem(vm);
	word value = hload(vm, ++vm->pc);
	frlockmem(vm);
	printf("%c%c%c%c", 
		(value >> 24) & 0xFF,
		(value >> 16) & 0xFF,
		(value >> 8) & 0xFF,
		value & 0xFF
	);

}

/* memmodrrr: set reg1 words starting at address reg0 to permission reg2 */
static inline __attribute__((always_inline)) void opcode_memmodrrr (struct vm *vm) {
	rlockmem(vm);
	word reg0 = hload(vm, ++vm->pc);
	word reg1 = hload(vm, ++vm->pc);
	word reg2 = hload(vm, ++vm->pc);
	frlockmem(vm);

	word address = rload(vm, reg0);
	word count = rload(vm, reg1);
	word perm = rload(vm, reg2);

#ifndef NO_MEMGUARD
	if (perm & ~(VMPERM_R | VMPERM_W | VMPERM_X)) {
		vm->error = VMERRFATAL;
		vm->errcode = VMERRCODEMEMPERM;
		vm->errmsg = "Invalid Memory Permission!";
		error(vm);
	}

	wlockmem(vm);
	checkrange(vm, address, count);
	permset(vm, address, count, (byte)perm);
	fwlockmem(vm);
#else
	(void)address; (void)count; (void)perm;
#endif
}

/* interrupt family */

/* interrupt inline */
static inline __attribute__((always_inline)) void opcode_intl (struct vm *vm) {
	rlockmem(vm);
	word value = hload(vm, ++vm->pc);
	frlockmem(vm);

	if (value >= VMNINTERRUPTS || vm->interrupts[value] == NULL) {
		vm->error = VMERRFATAL,
		vm->errcode = VMERRCODEINVALINT,
		vm->errmsg = "Invalid interrupt!";
		error(vm);
		return;
	}

	vm->interrupts[value](vm);
}

