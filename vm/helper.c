#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>
#include <string.h>
#include <stdarg.h>
#include <setjmp.h>
#include "vm.h"
#include "locks.c"

void vmprint (struct vm *vm, FILE *stream, const char *format, ...) {
	va_list args;
	va_start(args, format);
	vfprintf(stream, format, args);
	va_end(args);
}	

void fatal (struct vm *vm) {
	vmprint(vm, vmstderr, "Double fault: Fault %u: %s\n", vm->errcode, vm->errmsg);
	if (vm->inerr == 1) { 
		vmprint(vm, vmstderr, "Triple fault!\n");
		longjmp(vm->exit, 0);
	}

	vm->inerr = 1;
	vmdump(vm);
	longjmp(vm->exit, 0);
}

void regfail (struct vm *vm, word num) {
	vm->error = VMERRFATAL;
	vm->errcode = VMERRCODEINVALREG;
	faultargs(vm, num, num > 63 ? VMREGNONE : VMREGLOCKED, 0);
	vm->errmsg = num > 63 ? "Invalid Register!" : "Register locked in user mode!";
	error(vm);
	__builtin_unreachable();	/* a fatal error never returns */
}

void permfail (struct vm *vm, word address, dword count, word vaddr, dword vcount, byte need) {
	(void)vcount;
	faultargs(vm, vaddr, need, permany(vm, address, count, VMPERM_S) != 0);
	vm->error = VMERRFATAL;
	vm->errcode = VMERRCODEMEMPERM;
	vm->errmsg = (VM_USER(vm) && permany(vm, address, count, VMPERM_S)) ? "Staff Memory Violation!" : "Memory Permission Violation!";
	error(vm);
	__builtin_unreachable();	/* a fatal error never returns */
}

static int rangeok (struct vm *vm, dword v, dword count) {
	return v + count <= 0x100000000ULL && mm_valid(vm, (word)v, count);
}

static word nextipc (struct vm *vm) {
	if (!mm_valid(vm, vm->ipc, 1)) return 0;

	switch (vm->heap[xlate(vm, vm->ipc)]) {
#define OPCODE(name, value, func, args) \
		case value: return vm->ipc + (word)sizeof(args);
#include "opcodes.def"
#undef OPCODE
	}

	return 0;
}

static void setfaultinfo (struct vm *vm, word code) {
	for (word i = 0; i < VMNFINFO; i++) vm->finfo[i] = 0;
	vm->finfo[0] = VM_USER(vm);
	vm->finfo[1] = nextipc(vm);
	for (word i = 0; i < 3; i++) {
		vm->finfo[i + 2] = vm->fpend[i];
		vm->fpend[i] = 0;
	}

	/* info 3 of malformed input: the opcode word */
	if (code + 1 == VMERRCODEMALFORMEDINPUT && mm_valid(vm, vm->ipc, 1))
		vm->finfo[3] = vm->heap[xlate(vm, vm->ipc)];
}

void error (struct vm *vm) {
	if (vm->error != VMERRFATAL) return;

	word idt  = vm->registers[62];
	word sp   = vm->registers[63];
	word code = vm->errcode - 1; /* XXX hotpatch */

	/* the IDT and the stack are virtual addresses, like the rest */
	if (vm->infault || idt == 0 || code >= VMNFAULTS ||
		!rangeok(vm, (dword)idt + code, 1) ||
		!rangeok(vm, (dword)sp + 1, 2)) fatal(vm);

	word h = vm->heap[xlate(vm, idt + code)];
	if (h == 0 || h >= vm->codesize) fatal(vm);
#ifndef NO_MEMGUARD
	if (!vpermrange(vm, sp + 1, 2, VMPERM_W)) fatal(vm);
#endif

	vm->heap[xlate(vm, ++sp)] = vm->ipc;	/* start of the faulting instruction */
	vm->heap[xlate(vm, ++sp)] = code;
	vm->registers[63] = sp;

	if (vm->lk == 1) frlockmem(vm);		/* the faulting instruction may hold a lock; */
	else if (vm->lk == 2) fwlockmem(vm);	/* longjmp would leak it */

	setfaultinfo(vm, code);
	vm->fmode = VM_USER(vm);		/* iret returns to the mode that faulted */
	psetmode(vm, 0);			/* and the handler runs in staff mode */
	vm->infault = 1;
	vm->pc = h;
	longjmp(vm->jb, 1);			/* abandon the instruction */
}

void vmdump (struct vm *vm) {
	vmprint(vm, vmstderr, "pc : 0x%08" PRIX32 "\nsp : 0x%08" PRIX32 "\n", vm->pc, vm->registers[63]);

	vm->inerr = 1;

	for (word i = 0; i < 64; i++) {
		vmprint(vm, vmstderr, "r%02d: 0x%08" PRIX32, i, vm->registers[i]);
			if (i % 4 == 3) vmprint(vm, vmstderr, "\n");
			else vmprint(vm, vmstderr, "  |  ");
	}

	for (word i = 0; i < VMNDREGS; i++) {
		vmprint(vm, vmstderr, "d%02d: 0x%016" PRIX64, i, vm->dregisters[i]);
		if (i % 2 == 1) vmprint(vm, vmstderr, "\n");
		else vmprint(vm, vmstderr, "  |  ");
	}

	vmprint(vm, vmstderr, "Instructions:\n");
	word index = vm->pc >= 4 ? vm->pc - 4 : 0;
	word highest = vm->pc + 3;

	while (index < highest) {
		/* addresses are virtual; one that maps outside the heap has nothing to show */
		if (!mm_valid(vm, index, 1)) {
			index++;
			continue;
		}
		word at = xlate(vm, index);
		vmprint(vm, vmstderr, "0x%08" PRIX32 ": 0x%08" PRIX32 " (%s)", index, vm->heap[at], opcname(vm->heap[at]));
		if (vm->pc == index) vmprint(vm, vmstderr, " <= currently here");
		vmprint(vm, vmstderr, "\n");
		index++;
	}

	vmprint(vm, vmstderr, "Stack trace:\n");
	word sp = vm->registers[63];

	for (word i = 0; i < 6 && i <= sp; i++) {
		if (!mm_valid(vm, sp - i, 1)) continue;
		word data = hload(vm, sp - i);
		vmprint(vm, vmstderr, "0x%08" PRIX32 " | 0x%08" PRIX32 "\n", sp - i, data);
	}

}

const char *opcname(word opcode) {
	switch (opcode) {
#define OPCODE(name, value, func, args) \
			case value: return #func;
#include "opcodes.def"
#undef OPCODE

		default: return "unknown";
	}
}

void setbit (word *reg, unsigned int bit) {
	*reg |= (word)(1u << (31 - bit));
}

void unsetbit (word *reg, unsigned int bit) {
	*reg &= ~((word)1u << (31 - bit));
}

unsigned int checkbit (word value, unsigned int bit) {
	return (value >> (31 - bit)) & 1u;
}

void wordcmp (word unum0, word unum1, word *reg) {
	/* XXX naieve implimentation */

	sword num0 = (sword)unum0;
	sword num1 = (sword)unum1;

	*reg = 0;
	if (num0 == num1) setbit(reg, 0);
	if (!(num0 == num1)) setbit(reg, 1);
	if (num0 > num1) setbit(reg, 2);
	if (!(num0 > num1)) setbit(reg, 3);
	if (num0 < num1) setbit(reg, 4);
	if (!(num0 < num1)) setbit(reg, 5);
	if (num0 >= num1) setbit(reg, 6);
	if (!(num0 >= num1)) setbit(reg, 7);
	if (num0 <= num1) setbit(reg, 8);
	if (!(num0 <= num1)) setbit(reg, 9);
}

/* same thing but double words */
void dwordcmp (dword unum0, dword unum1, word *reg) {
	sdword num0 = (sdword)unum0;
	sdword num1 = (sdword)unum1;

	*reg = 0;
	if (num0 == num1) setbit(reg, 0);
	if (!(num0 == num1)) setbit(reg, 1);
	if (num0 > num1) setbit(reg, 2);
	if (!(num0 > num1)) setbit(reg, 3);
	if (num0 < num1) setbit(reg, 4);
	if (!(num0 < num1)) setbit(reg, 5);
	if (num0 >= num1) setbit(reg, 6);
	if (!(num0 >= num1)) setbit(reg, 7);
	if (num0 <= num1) setbit(reg, 8);
	if (!(num0 <= num1)) setbit(reg, 9);
}

/* same packed result as wordcmp, but unsigned */
void uwordcmp (word num0, word num1, word *reg) {
	*reg = 0;
	if (num0 == num1) setbit(reg, 0);
	if (!(num0 == num1)) setbit(reg, 1);
	if (num0 > num1) setbit(reg, 2);
	if (!(num0 > num1)) setbit(reg, 3);
	if (num0 < num1) setbit(reg, 4);
	if (!(num0 < num1)) setbit(reg, 5);
	if (num0 >= num1) setbit(reg, 6);
	if (!(num0 >= num1)) setbit(reg, 7);
	if (num0 <= num1) setbit(reg, 8);
	if (!(num0 <= num1)) setbit(reg, 9);
}

/* same packed result as dwordcmp, but unsigned */
void udwordcmp (dword num0, dword num1, word *reg) {
	*reg = 0;
	if (num0 == num1) setbit(reg, 0);
	if (!(num0 == num1)) setbit(reg, 1);
	if (num0 > num1) setbit(reg, 2);
	if (!(num0 > num1)) setbit(reg, 3);
	if (num0 < num1) setbit(reg, 4);
	if (!(num0 < num1)) setbit(reg, 5);
	if (num0 >= num1) setbit(reg, 6);
	if (!(num0 >= num1)) setbit(reg, 7);
	if (num0 <= num1) setbit(reg, 8);
	if (!(num0 <= num1)) setbit(reg, 9);
}

/* same deal, but floating-point */
void fpcmp (dword bits0, dword bits1, word *reg) {
	double num0, num1;
	memcpy(&num0, &bits0, sizeof num0);
	memcpy(&num1, &bits1, sizeof num1);

	*reg = 0;
	if (num0 == num1) setbit(reg, 0);
	if (!(num0 == num1)) setbit(reg, 1);
	if (num0 > num1) setbit(reg, 2);
	if (!(num0 > num1)) setbit(reg, 3);
	if (num0 < num1) setbit(reg, 4);
	if (!(num0 < num1)) setbit(reg, 5);
	if (num0 >= num1) setbit(reg, 6);
	if (!(num0 >= num1)) setbit(reg, 7);
	if (num0 <= num1) setbit(reg, 8);
	if (!(num0 <= num1)) setbit(reg, 9);
	if (num0 != num0 || num1 != num1) setbit(reg, 10);
}

void bwrite (struct vm *vm, word index, word bpos, byte value) {
	word shift = (3 - bpos) * 8;
	word mask = 0xFFu << shift;
	word data = hload(vm, index);
	word new = (data & ~mask) | ((word)value << shift);
	hstore(vm, index, new);
}

byte bread (struct vm *vm, word index, word bpos) {
	word shift = (3 - bpos) * 8;
	word data = hload(vm, index);
	return (byte)((data >> shift) & 0xFFu);
}

byte breads (struct vm *vm, word baddr) {
	word index = baddr / 4;
	word pos = baddr & 3u;
	return bread(vm, index, pos);
}

void bwrites (struct vm *vm, word baddr, byte data) {
	word index = baddr / 4;
	word pos = baddr & 3u;
	bwrite(vm, index, pos, data);
}
