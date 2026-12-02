#include <stdio.h>
#include <stdlib.h>
#include "vm.h"

/* NOP */
static inline void opcode_nop (struct vm *vm) {
	(void)vm;
}

/* HALT */
static inline void opcode_halt (struct vm *vm) {
	vm->halted = 1;
	exit(0);
}

/* return from fault handler */
static inline void opcode_iret (struct vm *vm) {
	word sp = vm->registers[63];

	if (!vm->infault || sp >= vm->heapsize) {
		vm->error = VMERRFATAL;
		vm->errcode = VMERRCODEMALFORMEDINPUT;
		vm->errmsg = "iret outside a fault handler!";
		error(vm);
		return;
	}

	vm->pc = vm->heap[sp] - 1;	/* NEXT() adds one back */
	vm->registers[63] = sp - 1;
	vm->infault = 0;
}

/* special; used to mark the end of a table */
static inline void opcode___end (struct vm *vm) {
	(void)vm;
}

/* print family */

/* register -> stdout */
static inline void opcode_printr (struct vm *vm) {
	rlockmem(vm);
	word reg = vm->heap[++vm->pc];
	frlockmem(vm);
	word value = vm->registers[reg];
	printf("%c%c%c%c", 
		(value >> 24) & 0xFF,
		(value >> 16) & 0xFF,
		(value >> 8) & 0xFF,
		value & 0xFF
	);
}

/* heap -> stdout */
static inline void opcode_printh (struct vm *vm) {
	rlockmem(vm);
	word addr = vm->heap[++vm->pc];
	word value = vm->heap[addr];
	frlockmem(vm);
	printf("%c%c%c%c", 
		(value >> 24) & 0xFF,
		(value >> 16) & 0xFF,
		(value >> 8) & 0xFF,
		value & 0xFF
	);
}

/* inline -> stdout */
static inline void opcode_printl (struct vm *vm) {
	rlockmem(vm);
	word value = vm->heap[++vm->pc];
	frlockmem(vm);
	printf("%c%c%c%c", 
		(value >> 24) & 0xFF,
		(value >> 16) & 0xFF,
		(value >> 8) & 0xFF,
		value & 0xFF
	);

}

/* interrupt family */

/* interrupt inline */
static inline void opcode_intl (struct vm *vm) {
	rlockmem(vm);
	word value = vm->heap[++vm->pc];
	frlockmem(vm);

	if (vm->interrupts[value] == NULL) {
		vm->error = VMERRFATAL,
		vm->errcode = VMERRCODEINVALINT,
		vm->errmsg = "Invalid interrupt!";
		error(vm);
		return;
	}

	vm->interrupts[value](vm);
}

