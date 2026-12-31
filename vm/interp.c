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
	case VMOPCODE_FLOOPNZRL:
	case VMOPCODE_DROPL: case VMOPCODE_DROPR: case VMOPCODE_IRET: case VMOPCODE_TRET:
	case VMOPCODE_INTL:
	case VMOPCODE_FCALL0LL:
	case VMOPCODE_FCALL0LR:
	case VMOPCODE_FCALL0RL:
	case VMOPCODE_FCALL0RR:
	case VMOPCODE_FCALL1LLL:
	case VMOPCODE_FCALL1LLR:
	case VMOPCODE_FCALL1LRL:
	case VMOPCODE_FCALL1LRR:
	case VMOPCODE_FCALL1RLL:
	case VMOPCODE_FCALL1RLR:
	case VMOPCODE_FCALL1RRL:
	case VMOPCODE_FCALL1RRR:
	case VMOPCODE_FCALL1HLL:
	case VMOPCODE_FCALL1HLR:
	case VMOPCODE_FCALL1HRL:
	case VMOPCODE_FCALL1HRR:
	case VMOPCODE_FCALL2LLLL:
	case VMOPCODE_FCALL2LLLR:
	case VMOPCODE_FCALL2LLRL:
	case VMOPCODE_FCALL2LLRR:
	case VMOPCODE_FCALL2LRLL:
	case VMOPCODE_FCALL2LRLR:
	case VMOPCODE_FCALL2LRRL:
	case VMOPCODE_FCALL2LRRR:
	case VMOPCODE_FCALL2LHLL:
	case VMOPCODE_FCALL2LHLR:
	case VMOPCODE_FCALL2LHRL:
	case VMOPCODE_FCALL2LHRR:
	case VMOPCODE_FCALL2RLLL:
	case VMOPCODE_FCALL2RLLR:
	case VMOPCODE_FCALL2RLRL:
	case VMOPCODE_FCALL2RLRR:
	case VMOPCODE_FCALL2RRLL:
	case VMOPCODE_FCALL2RRLR:
	case VMOPCODE_FCALL2RRRL:
	case VMOPCODE_FCALL2RRRR:
	case VMOPCODE_FCALL2RHLL:
	case VMOPCODE_FCALL2RHLR:
	case VMOPCODE_FCALL2RHRL:
	case VMOPCODE_FCALL2RHRR:
	case VMOPCODE_FCALL2HLLL:
	case VMOPCODE_FCALL2HLLR:
	case VMOPCODE_FCALL2HLRL:
	case VMOPCODE_FCALL2HLRR:
	case VMOPCODE_FCALL2HRLL:
	case VMOPCODE_FCALL2HRLR:
	case VMOPCODE_FCALL2HRRL:
	case VMOPCODE_FCALL2HRRR:
	case VMOPCODE_FCALL2HHLL:
	case VMOPCODE_FCALL2HHLR:
	case VMOPCODE_FCALL2HHRL:
	case VMOPCODE_FCALL2HHRR:
	case VMOPCODE_FCALL3LLLLL:
	case VMOPCODE_FCALL3LLLLR:
	case VMOPCODE_FCALL3LLLRL:
	case VMOPCODE_FCALL3LLLRR:
	case VMOPCODE_FCALL3RRRLL:
	case VMOPCODE_FCALL3RRRLR:
	case VMOPCODE_FCALL3RRRRL:
	case VMOPCODE_FCALL3RRRRR:
	case VMOPCODE_FCALL3HHHLL:
	case VMOPCODE_FCALL3HHHLR:
	case VMOPCODE_FCALL3HHHRL:
	case VMOPCODE_FCALL3HHHRR:
	case VMOPCODE_FCALL4LLLLLL:
	case VMOPCODE_FCALL4LLLLLR:
	case VMOPCODE_FCALL4LLLLRL:
	case VMOPCODE_FCALL4LLLLRR:
	case VMOPCODE_FCALL4RRRRLL:
	case VMOPCODE_FCALL4RRRRLR:
	case VMOPCODE_FCALL4RRRRRL:
	case VMOPCODE_FCALL4RRRRRR:
	case VMOPCODE_FCALL4HHHHLL:
	case VMOPCODE_FCALL4HHHHLR:
	case VMOPCODE_FCALL4HHHHRL:
	case VMOPCODE_FCALL4HHHHRR:
	case VMOPCODE_FCALL5LLLLLLL:
	case VMOPCODE_FCALL5LLLLLLR:
	case VMOPCODE_FCALL5LLLLLRL:
	case VMOPCODE_FCALL5LLLLLRR:
	case VMOPCODE_FCALL5RRRRRLL:
	case VMOPCODE_FCALL5RRRRRLR:
	case VMOPCODE_FCALL5RRRRRRL:
	case VMOPCODE_FCALL5RRRRRRR:
	case VMOPCODE_FCALL5HHHHHLL:
	case VMOPCODE_FCALL5HHHHHLR:
	case VMOPCODE_FCALL5HHHHHRL:
	case VMOPCODE_FCALL5HHHHHRR:
	case VMOPCODE_FCALL6LLLLLLLL:
	case VMOPCODE_FCALL6LLLLLLLR:
	case VMOPCODE_FCALL6LLLLLLRL:
	case VMOPCODE_FCALL6LLLLLLRR:
	case VMOPCODE_FCALL6RRRRRRLL:
	case VMOPCODE_FCALL6RRRRRRLR:
	case VMOPCODE_FCALL6RRRRRRRL:
	case VMOPCODE_FCALL6RRRRRRRR:
	case VMOPCODE_FCALL6HHHHHHLL:
	case VMOPCODE_FCALL6HHHHHHLR:
	case VMOPCODE_FCALL6HHHHHHRL:
	case VMOPCODE_FCALL6HHHHHHRR:
	case VMOPCODE_FCALL7LLLLLLLLL:
	case VMOPCODE_FCALL7LLLLLLLLR:
	case VMOPCODE_FCALL7LLLLLLLRL:
	case VMOPCODE_FCALL7LLLLLLLRR:
	case VMOPCODE_FCALL7RRRRRRRLL:
	case VMOPCODE_FCALL7RRRRRRRLR:
	case VMOPCODE_FCALL7RRRRRRRRL:
	case VMOPCODE_FCALL7RRRRRRRRR:
	case VMOPCODE_FCALL7HHHHHHHLL:
	case VMOPCODE_FCALL7HHHHHHHLR:
	case VMOPCODE_FCALL7HHHHHHHRL:
	case VMOPCODE_FCALL7HHHHHHHRR:
	case VMOPCODE_FCALL8LLLLLLLLLL:
	case VMOPCODE_FCALL8LLLLLLLLLR:
	case VMOPCODE_FCALL8LLLLLLLLRL:
	case VMOPCODE_FCALL8LLLLLLLLRR:
	case VMOPCODE_FCALL8RRRRRRRRLL:
	case VMOPCODE_FCALL8RRRRRRRRLR:
	case VMOPCODE_FCALL8RRRRRRRRRL:
	case VMOPCODE_FCALL8RRRRRRRRRR:
	case VMOPCODE_FCALL8HHHHHHHHLL:
	case VMOPCODE_FCALL8HHHHHHHHLR:
	case VMOPCODE_FCALL8HHHHHHHHRL:
	case VMOPCODE_FCALL8HHHHHHHHRR:
	case VMOPCODE_FLOOPINCRRL: case VMOPCODE_FULOOPINCRRL:
	case VMOPCODE_CALLL: case VMOPCODE_RETR:
	case VMOPCODE_JMPH: case VMOPCODE_INTR: case VMOPCODE_FJMPNZRL:
	case VMOPCODE_FJMPGRRL: case VMOPCODE_FJMPGRLL: case VMOPCODE_FJMPGERRL:
	case VMOPCODE_FJMPGERLL: case VMOPCODE_FUJMPGRRL: case VMOPCODE_FUJMPGRLL:
	case VMOPCODE_FUJMPGERRL: case VMOPCODE_FUJMPGERLL:
		return 1;
	default:
		return 0;
	}
}

static inline void opcode_invalid (struct vm *vm) {
	vm->error = VMERRFATAL;
	vm->errcode = VMERRCODEMALFORMEDINPUT;
	faultargs(vm, VMBADOPCODE, 0, 0);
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
