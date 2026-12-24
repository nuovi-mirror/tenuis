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
	case VMOPCODE_CALL0LL:
	case VMOPCODE_CALL0LR:
	case VMOPCODE_CALL0RL:
	case VMOPCODE_CALL0RR:
	case VMOPCODE_CALL1LLL:
	case VMOPCODE_CALL1LLR:
	case VMOPCODE_CALL1LRL:
	case VMOPCODE_CALL1LRR:
	case VMOPCODE_CALL1RLL:
	case VMOPCODE_CALL1RLR:
	case VMOPCODE_CALL1RRL:
	case VMOPCODE_CALL1RRR:
	case VMOPCODE_CALL1HLL:
	case VMOPCODE_CALL1HLR:
	case VMOPCODE_CALL1HRL:
	case VMOPCODE_CALL1HRR:
	case VMOPCODE_CALL2LLLL:
	case VMOPCODE_CALL2LLLR:
	case VMOPCODE_CALL2LLRL:
	case VMOPCODE_CALL2LLRR:
	case VMOPCODE_CALL2LRLL:
	case VMOPCODE_CALL2LRLR:
	case VMOPCODE_CALL2LRRL:
	case VMOPCODE_CALL2LRRR:
	case VMOPCODE_CALL2LHLL:
	case VMOPCODE_CALL2LHLR:
	case VMOPCODE_CALL2LHRL:
	case VMOPCODE_CALL2LHRR:
	case VMOPCODE_CALL2RLLL:
	case VMOPCODE_CALL2RLLR:
	case VMOPCODE_CALL2RLRL:
	case VMOPCODE_CALL2RLRR:
	case VMOPCODE_CALL2RRLL:
	case VMOPCODE_CALL2RRLR:
	case VMOPCODE_CALL2RRRL:
	case VMOPCODE_CALL2RRRR:
	case VMOPCODE_CALL2RHLL:
	case VMOPCODE_CALL2RHLR:
	case VMOPCODE_CALL2RHRL:
	case VMOPCODE_CALL2RHRR:
	case VMOPCODE_CALL2HLLL:
	case VMOPCODE_CALL2HLLR:
	case VMOPCODE_CALL2HLRL:
	case VMOPCODE_CALL2HLRR:
	case VMOPCODE_CALL2HRLL:
	case VMOPCODE_CALL2HRLR:
	case VMOPCODE_CALL2HRRL:
	case VMOPCODE_CALL2HRRR:
	case VMOPCODE_CALL2HHLL:
	case VMOPCODE_CALL2HHLR:
	case VMOPCODE_CALL2HHRL:
	case VMOPCODE_CALL2HHRR:
	case VMOPCODE_CALL3LLLLL:
	case VMOPCODE_CALL3LLLLR:
	case VMOPCODE_CALL3LLLRL:
	case VMOPCODE_CALL3LLLRR:
	case VMOPCODE_CALL3RRRLL:
	case VMOPCODE_CALL3RRRLR:
	case VMOPCODE_CALL3RRRRL:
	case VMOPCODE_CALL3RRRRR:
	case VMOPCODE_CALL3HHHLL:
	case VMOPCODE_CALL3HHHLR:
	case VMOPCODE_CALL3HHHRL:
	case VMOPCODE_CALL3HHHRR:
	case VMOPCODE_CALL4LLLLLL:
	case VMOPCODE_CALL4LLLLLR:
	case VMOPCODE_CALL4LLLLRL:
	case VMOPCODE_CALL4LLLLRR:
	case VMOPCODE_CALL4RRRRLL:
	case VMOPCODE_CALL4RRRRLR:
	case VMOPCODE_CALL4RRRRRL:
	case VMOPCODE_CALL4RRRRRR:
	case VMOPCODE_CALL4HHHHLL:
	case VMOPCODE_CALL4HHHHLR:
	case VMOPCODE_CALL4HHHHRL:
	case VMOPCODE_CALL4HHHHRR:
	case VMOPCODE_CALL5LLLLLLL:
	case VMOPCODE_CALL5LLLLLLR:
	case VMOPCODE_CALL5LLLLLRL:
	case VMOPCODE_CALL5LLLLLRR:
	case VMOPCODE_CALL5RRRRRLL:
	case VMOPCODE_CALL5RRRRRLR:
	case VMOPCODE_CALL5RRRRRRL:
	case VMOPCODE_CALL5RRRRRRR:
	case VMOPCODE_CALL5HHHHHLL:
	case VMOPCODE_CALL5HHHHHLR:
	case VMOPCODE_CALL5HHHHHRL:
	case VMOPCODE_CALL5HHHHHRR:
	case VMOPCODE_CALL6LLLLLLLL:
	case VMOPCODE_CALL6LLLLLLLR:
	case VMOPCODE_CALL6LLLLLLRL:
	case VMOPCODE_CALL6LLLLLLRR:
	case VMOPCODE_CALL6RRRRRRLL:
	case VMOPCODE_CALL6RRRRRRLR:
	case VMOPCODE_CALL6RRRRRRRL:
	case VMOPCODE_CALL6RRRRRRRR:
	case VMOPCODE_CALL6HHHHHHLL:
	case VMOPCODE_CALL6HHHHHHLR:
	case VMOPCODE_CALL6HHHHHHRL:
	case VMOPCODE_CALL6HHHHHHRR:
	case VMOPCODE_CALL7LLLLLLLLL:
	case VMOPCODE_CALL7LLLLLLLLR:
	case VMOPCODE_CALL7LLLLLLLRL:
	case VMOPCODE_CALL7LLLLLLLRR:
	case VMOPCODE_CALL7RRRRRRRLL:
	case VMOPCODE_CALL7RRRRRRRLR:
	case VMOPCODE_CALL7RRRRRRRRL:
	case VMOPCODE_CALL7RRRRRRRRR:
	case VMOPCODE_CALL7HHHHHHHLL:
	case VMOPCODE_CALL7HHHHHHHLR:
	case VMOPCODE_CALL7HHHHHHHRL:
	case VMOPCODE_CALL7HHHHHHHRR:
	case VMOPCODE_CALL8LLLLLLLLLL:
	case VMOPCODE_CALL8LLLLLLLLLR:
	case VMOPCODE_CALL8LLLLLLLLRL:
	case VMOPCODE_CALL8LLLLLLLLRR:
	case VMOPCODE_CALL8RRRRRRRRLL:
	case VMOPCODE_CALL8RRRRRRRRLR:
	case VMOPCODE_CALL8RRRRRRRRRL:
	case VMOPCODE_CALL8RRRRRRRRRR:
	case VMOPCODE_CALL8HHHHHHHHLL:
	case VMOPCODE_CALL8HHHHHHHHLR:
	case VMOPCODE_CALL8HHHHHHHHRL:
	case VMOPCODE_CALL8HHHHHHHHRR:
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
