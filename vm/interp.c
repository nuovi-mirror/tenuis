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

/* a is the physical address of the word at pc */
#ifndef NO_MEMGUARD
#define MAY_EXEC(vm, a) permbit((vm), (a), VMPERM_X)
#else
#define MAY_EXEC(vm, a) 1
#endif

#define DISPATCH() do { \
	if (vm->pc >= vm->codesize) return; \
	vm->ipc = vm->pc; \
	word ppc_ = MM_ACTIVE(vm) ? mm_xlate_slow(vm, vm->pc) : vm->pc; \
	if (!MAY_EXEC(vm, ppc_)) goto op_noexec; \
	word op_ = vm->heap[ppc_]; \
	if (op_ >= VMOPCODE_COUNT) goto op_invalid; \
	goto *dispatch[op_]; \
} while (0)

#define NEXT() do { \
	vm->pc++; \
	DISPATCH(); \
} while (0)

/* NEXT() for jumps: a backward one is where timers get checked. every loop
 * needs one, so straight-line instructions pay nothing */
#define NEXT_JUMP() do { \
	vm->pc++; \
	if (__builtin_expect(vm->timers.next != TIMER_NEVER, 0) && vm->pc <= vm->ipc) \
		goto op_timer; \
	DISPATCH(); \
} while (0)

/* folds to a constant for each opcode */
static inline __attribute__((always_inline)) int may_jump (word op) {
	switch (op) {
	case VMOPCODE_JMPL: case VMOPCODE_JMPR: case VMOPCODE_JMPS:
	case VMOPCODE_JMPERR: case VMOPCODE_JMPERL: case VMOPCODE_JMPERH:
	case VMOPCODE_JMPNERR: case VMOPCODE_JMPNERL: case VMOPCODE_JMPNERH:
	case VMOPCODE_JMPGRR: case VMOPCODE_JMPGRL: case VMOPCODE_JMPGRH:
	case VMOPCODE_JMPGERR: case VMOPCODE_JMPGERL: case VMOPCODE_JMPGERH:
	case VMOPCODE_FJMPZRL: case VMOPCODE_FJMPERRL: case VMOPCODE_FJMPERLL:
	case VMOPCODE_FJMPNERRL: case VMOPCODE_FJMPNERLL:
	case VMOPCODE_LOOPNZRL:
	case VMOPCODE_DROPL: case VMOPCODE_DROPR: case VMOPCODE_IRET: case VMOPCODE_TRET:
	case VMOPCODE_INTL:
	case VMOPCODE_FLOOPINCRRL: case VMOPCODE_FLOOPUINCRRL:
	case VMOPCODE_CALLL: case VMOPCODE_RETR:
	case VMOPCODE_JMPH: case VMOPCODE_INTR: case VMOPCODE_FJMPNZRL:
	case VMOPCODE_FJMPGRRL: case VMOPCODE_FJMPGRLL: case VMOPCODE_FJMPGERRL:
	case VMOPCODE_FJMPGERLL: case VMOPCODE_FJMPUGRRL: case VMOPCODE_FJMPUGRLL:
	case VMOPCODE_FJMPUGERRL: case VMOPCODE_FJMPUGERLL:
		return 1;
	default:
		return 0;
	}
}

static inline void opcode_invalid (struct vm *vm) {
	vm->error = VMERRFATAL;
	vm->errcode = VMERRCODEMALFORMEDINPUT;
	vm->errmsg = "Invalid opcode!";
	error(vm);
}

static void timer_enter (struct vm *vm, const struct timer_event *ev) {
	word frame[3];
	frame[0] = vm->pc;
	frame[1] = ev->elapsed > UINT32_MAX ? UINT32_MAX : (word)ev->elapsed;
	frame[2] = ev->id;

	wlockmem(vm);
	word sp = spload(vm);
	for (int i = 0; i < 3; i++) hstore(vm, ++sp, frame[i]);
	spstore(vm, sp);
	fwlockmem(vm);

#ifndef NO_MEMGUARD
	if (VM_USER(vm) && !ev->mode) {
		vm->tmode = 1;
		vm->intimer = 1;
		psetmode(vm, 0);
	}
#endif
	vm->pc = ev->handler;
}

/* at an instruction boundary: pc is the next instruction to run */
static void timer_poll (struct vm *vm) {
	if (--vm->timers.countdown != 0) return;
	vm->timers.countdown = TIMER_POLL;

	/* fault handlers are never interrupted */
	if (vm->infault || vm->intimer) return;

	uint64_t now = timer_now();
	struct timer_event ev;
	if (now < vm->timers.next || !timer_expire(&vm->timers, VM_USER(vm), now, &ev)) return;

	vm->ipc = vm->pc;
	timer_enter(vm, &ev);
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
#define OPCODE(name, value, handler, operands) L_##name: opcode_##handler(vm); \
	if (may_jump(VMOPCODE_##name)) NEXT_JUMP(); else NEXT();
#include "opcodes.def"
#undef OPCODE

	op_timer: timer_poll(vm); DISPATCH();

	/* opcode number out of range */
	op_invalid: opcode_invalid(vm); NEXT();
	/* does not return: checkperm() faults on the missing X bit */
	op_noexec: checkperm(vm, vm->pc, 1, VMPERM_X); return;
}
