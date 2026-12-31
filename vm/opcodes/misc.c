#include <stdio.h>
#include <stdlib.h>
#include <setjmp.h>
#include "vm.h"
#include "../locks.c"

/* NOP */
static inline __attribute__((always_inline)) void opcode_nop (struct vm *vm) {
	(void)vm;
}

/* HALT */
static inline __attribute__((always_inline)) void opcode_halt (struct vm *vm) {
	vm->halted = 1;
	longjmp(vm->exit, 0);
}

/* return from fault handler */
static inline __attribute__((always_inline)) void opcode_iret (struct vm *vm) {
	if (VM_USER(vm)) {
		vm->error = VMERRFATAL;
		vm->errcode = VMERRCODEMALFORMEDINPUT;
		faultargs(vm, VMBADMODE, 0, 0);
		vm->errmsg = "iret in user mode!";
		error(vm);
		return;
	}

	word sp = spload(vm);

	if (!vm->infault || !mm_valid(vm, sp, 1)) {
		vm->error = VMERRFATAL;
		vm->errcode = VMERRCODEMALFORMEDINPUT;
		faultargs(vm, VMBADCONTEXT, 0, 0);
		vm->errmsg = "iret outside a fault handler!";
		error(vm);
		return;
	}

	vm->pc = hload(vm, sp) - 1;	/* NEXT() adds one back */
	spstore(vm, sp - 1);
	vm->infault = 0;
	vm->errcode = VMERRNOERR;	/* reset back to no error */
	psetmode(vm, vm->fmode);	/* back to the mode that faulted */
}

static inline __attribute__((always_inline)) void finfo (struct vm *vm, word n, word reg) {
	if (VM_USER(vm) || !vm->infault) {
		vm->error = VMERRFATAL;
		vm->errcode = VMERRCODEMALFORMEDINPUT;
		faultargs(vm, VM_USER(vm) ? VMBADMODE : VMBADCONTEXT, 0, 0);
		vm->errmsg = "finfo outside a fault handler!";
		error(vm);
		return;
	}

	rstore(vm, reg, n < VMNFINFO ? vm->finfo[n] : 0);
}

static inline __attribute__((always_inline)) void opcode_finfolr (struct vm *vm) {
	word n = hload(vm, ++vm->pc);
	word reg = hload(vm, ++vm->pc);
	finfo(vm, n, reg);
}

static inline __attribute__((always_inline)) void opcode_finforr (struct vm *vm) {
	word nreg = hload(vm, ++vm->pc);
	word reg = hload(vm, ++vm->pc);
	finfo(vm, rload(vm, nreg), reg);
}

/* return from a timer routine */
static inline __attribute__((always_inline)) void opcode_tret (struct vm *vm) {
	if (VM_USER(vm)) {
		vm->error = VMERRFATAL;
		vm->errcode = VMERRCODEMALFORMEDINPUT;
		faultargs(vm, VMBADMODE, 0, 0);
		vm->errmsg = "tret in user mode!";
		error(vm);
		return;
	}

	rlockmem(vm);
	word sp = spload(vm);
	word addr = hload(vm, sp);
	frlockmem(vm);
	spstore(vm, sp - 1);
	vm->pc = addr - 1;	/* NEXT() adds one back */
#ifndef NO_MEMGUARD
	if (vm->intimer) {
		vm->intimer = 0;
		psetmode(vm, vm->tmode);
	}
#endif
}

/* drop to user-mode */
static inline __attribute__((always_inline)) void dropto (struct vm *vm, word addr) {
#ifndef NO_MEMGUARD
	psetmode(vm, 1);
	vm->infault = 0;
	vm->intimer = 0;
#endif
	vm->pc = addr - 1;	/* NEXT() adds one back */
}

static inline __attribute__((always_inline)) void opcode_dropl (struct vm *vm) {
	rlockmem(vm);
	word addr = hload(vm, ++vm->pc);
	frlockmem(vm);
	dropto(vm, addr);
}

static inline __attribute__((always_inline)) void opcode_dropr (struct vm *vm) {
	rlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	frlockmem(vm);
	dropto(vm, rload(vm, reg));
}

/* special; used to mark the end of a table */
static inline __attribute__((always_inline)) void opcode___end (struct vm *vm) {
	(void)vm;
}

/* print family */
/* XXX the print opcodes are mostly deprecated */

/* register -> stdout */
static inline __attribute__((always_inline)) void opcode_printr (struct vm *vm) {
	rlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	frlockmem(vm);
	word value = rload(vm, reg);
	vmprint(vm, vmstdout, "%c%c%c%c", 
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
	vmprint(vm, vmstdout, "%c%c%c%c", 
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
	vmprint(vm, vmstdout, "%c%c%c%c", 
		(value >> 24) & 0xFF,
		(value >> 16) & 0xFF,
		(value >> 8) & 0xFF,
		value & 0xFF
	);

}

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
	if (perm & ~(VMPERM_R | VMPERM_W | VMPERM_X | VMPERM_S)) {
		vm->error = VMERRFATAL;
		vm->errcode = VMERRCODEMEMPERM;
		vm->errmsg = "Invalid Memory Permission!";
		faultargs(vm, address, perm, 0);
		error(vm);
	}

	wlockmem(vm);
	checkrange(vm, address, count, (byte)perm);

	if (VM_USER(vm)) {
		/* user mode can only remove permissions */
		const char *why = NULL;
		if (vpermany(vm, address, count, VMPERM_S)) why = "Staff Memory Violation!";
		else if (perm & VMPERM_S) why = "Permission escalation denied!";
		else for (unsigned int p = 0; p < 3; p++)
			if ((perm & (1u << p)) && !vpermrange(vm, address, count, (byte)(1u << p)))
				why = "Permission escalation denied!";

		if (why) {
			vm->error = VMERRFATAL;
			vm->errcode = VMERRCODEMEMPERM;
			vm->errmsg = why;
			faultargs(vm, address, perm, vpermany(vm, address, count, VMPERM_S) != 0);
			error(vm);
		}
	}

	vpermset(vm, address, count, (byte)perm);
	fwlockmem(vm);
#else
	(void)address; (void)count; (void)perm;
#endif
}

/* interrupt family */

/* nonzero if user mode may not call the interrupt. value must be below VMNINTERRUPTS */
static inline __attribute__((always_inline)) int intdenied (const struct vm *vm, word value) {
	return (__atomic_load_n(&vm->intdeny[value >> 6], __ATOMIC_RELAXED) >> (value & 63)) & 1;
}

static inline __attribute__((always_inline)) void intsetdeny (struct vm *vm, word value, int deny) {
	if (VM_USER(vm)) {
		vm->error = VMERRFATAL;
		vm->errcode = VMERRCODEMALFORMEDINPUT;
		faultargs(vm, VMBADMODE, 0, 0);
		vm->errmsg = "interrupt enable/disable in user mode!";
		error(vm);
		return;
	}

	if (value >= VMNINTERRUPTS) {
		vm->error = VMERRFATAL;
		vm->errcode = VMERRCODEINVALINT;
		faultargs(vm, value, VMINTRANGE, 0);
		vm->errmsg = "Invalid interrupt!";
		error(vm);
		return;
	}

	dword bit = 1ULL << (value & 63);
	if (deny) __atomic_fetch_or(&vm->intdeny[value >> 6], bit, __ATOMIC_RELAXED);
	else __atomic_fetch_and(&vm->intdeny[value >> 6], ~bit, __ATOMIC_RELAXED);
}

/* intdisl n / intdisr reg: user mode can no longer call interrupt n */
static inline __attribute__((always_inline)) void opcode_intdisl (struct vm *vm) {
	rlockmem(vm);
	word value = hload(vm, ++vm->pc);
	frlockmem(vm);
	intsetdeny(vm, value, 1);
}

static inline __attribute__((always_inline)) void opcode_intdisr (struct vm *vm) {
	rlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	frlockmem(vm);
	intsetdeny(vm, rload(vm, reg), 1);
}

/* intenl n / intenr reg: undo intdis*; nothing happens if n was not disabled */
static inline __attribute__((always_inline)) void opcode_intenl (struct vm *vm) {
	rlockmem(vm);
	word value = hload(vm, ++vm->pc);
	frlockmem(vm);
	intsetdeny(vm, value, 0);
}

static inline __attribute__((always_inline)) void opcode_intenr (struct vm *vm) {
	rlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	frlockmem(vm);
	intsetdeny(vm, rload(vm, reg), 0);
}

static inline __attribute__((always_inline)) void interrupt (struct vm *vm, word value) {
	if (value >= VMNINTERRUPTS || vm->interrupts[value] == NULL) {
		faultargs(vm, value, value >= VMNINTERRUPTS ? VMINTRANGE : VMINTNONE, 0);
		vm->error = VMERRFATAL,
		vm->errcode = VMERRCODEINVALINT,
		vm->errmsg = "Invalid interrupt!";
		error(vm);
		return;
	}

	if (VM_USER(vm) && intdenied(vm, value)) {
		vm->error = VMERRFATAL;
		vm->errcode = VMERRCODEINVALINT;
		faultargs(vm, value, VMINTDENIED, 0);
		vm->errmsg = "Interrupt disabled in user mode!";
		error(vm);
		return;
	}

	vm->interrupts[value](vm);
	vm->timers.countdown = 1;
}

/* interrupt inline */
static inline __attribute__((always_inline)) void opcode_intl (struct vm *vm) {
	rlockmem(vm);
	word value = hload(vm, ++vm->pc);
	frlockmem(vm);
	interrupt(vm, value);
}

/* interrupt, number in register */
static inline __attribute__((always_inline)) void opcode_intr (struct vm *vm) {
	rlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	frlockmem(vm);
	interrupt(vm, rload(vm, reg));
}
