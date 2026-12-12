#ifndef INTERP
#error "interp.c is a template; compile vm_single.c / vm_multi.c instead"
#endif

#include "vm.h"
#include "opcodes.h"
#include <stdlib.h>

#if !defined(__GNUC__)
#error "requires GNU computed goto (GCC/Clang)"
#endif

#define VMOPCODE_COUNT (VMOPCODE___END + 1)

#ifndef NO_MEMGUARD
#define MAY_EXEC(vm) permbit((vm), (vm)->pc, VMPERM_X)
#else
#define MAY_EXEC(vm) 1
#endif

/* dispatch on the opcode at pc without advancing */
#define DISPATCH() do { \
	if (vm->pc >= vm->codesize) return; \
	vm->ipc = vm->pc; \
	if (!MAY_EXEC(vm)) goto op_noexec; \
	word op_ = vm->heap[vm->pc]; \
	if (op_ >= VMOPCODE_COUNT) goto op_invalid; \
	goto *dispatch[op_]; \
} while (0)

#define NEXT() do { \
	vm->pc++; \
	DISPATCH(); \
} while (0)

static inline void opcode_invalid (struct vm *vm) {
	vm->error = VMERRFATAL;
	vm->errcode = VMERRCODEMALFORMEDINPUT;
	vm->errmsg = "Invalid opcode!";
	error(vm);
}

void INTERP (struct vm *vm) {
	/* one entry per line of opcodes.def */
	static const void *const dispatch[VMOPCODE_COUNT] = {
#define OPCODE(name, value, handler, operands) [VMOPCODE_##name] = &&L_##name,
#include "opcodes.def"
#undef OPCODE
	};

	DISPATCH();

	/* one label per line of opcodes.def */
#define OPCODE(name, value, handler, operands) L_##name: opcode_##handler(vm); NEXT();
#include "opcodes.def"
#undef OPCODE

	/* opcode number out of range */
	op_invalid: opcode_invalid(vm); NEXT();
	/* does not return: checkperm() faults on the missing X bit */
	op_noexec: checkperm(vm, vm->pc, 1, VMPERM_X); return;
}
