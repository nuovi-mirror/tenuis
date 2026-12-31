#include "vm.h"
#include "../locks.c"

/* the host word behind a virtual address, checked for the access needed */
static inline __attribute__((always_inline)) word *atomicword (struct vm *vm, word address, byte need) {
	word v = address;
	address = xlate(vm, v);
	checkaddr(vm, address, v, 1, need);
	if (need & VMPERM_R) checkpermp(vm, address, 1, VMPERM_R, v);
	if (need & VMPERM_W) checkpermp(vm, address, 1, VMPERM_W, v);
	return &vm->heap[address];
}

/* compare and swap; address, expected (receives the old value), new */
static inline __attribute__((always_inline)) void opcode_casrrr (struct vm *vm) {
	rlockmem(vm);
	word areg = hload(vm, ++vm->pc);
	word ereg = hload(vm, ++vm->pc);
	word nreg = hload(vm, ++vm->pc);
	word address = rload(vm, areg);
	word expected = rload(vm, ereg);
	word desired = rload(vm, nreg);

	word *p = atomicword(vm, address, VMPERM_R | VMPERM_W);
	/* on failure expected is overwritten with what was there; on success
	 * it already is what was there */
	__atomic_compare_exchange_n(p, &expected, desired, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
	rstore(vm, ereg, expected);
	frlockmem(vm);
}

/* atomic load; address, destination */
static inline __attribute__((always_inline)) void opcode_aloadrr (struct vm *vm) {
	rlockmem(vm);
	word areg = hload(vm, ++vm->pc);
	word dreg = hload(vm, ++vm->pc);

	word *p = atomicword(vm, rload(vm, areg), VMPERM_R);
	rstore(vm, dreg, __atomic_load_n(p, __ATOMIC_SEQ_CST));
	frlockmem(vm);
}

/* atomic store; value, address */
static inline __attribute__((always_inline)) void opcode_astorerr (struct vm *vm) {
	rlockmem(vm);
	word vreg = hload(vm, ++vm->pc);
	word areg = hload(vm, ++vm->pc);
	word value = rload(vm, vreg);

	word *p = atomicword(vm, rload(vm, areg), VMPERM_W);
	__atomic_store_n(p, value, __ATOMIC_SEQ_CST);
	frlockmem(vm);
}

/* atomic exchange; address, new, old */
static inline __attribute__((always_inline)) void opcode_xchgrrr (struct vm *vm) {
	rlockmem(vm);
	word areg = hload(vm, ++vm->pc);
	word nreg = hload(vm, ++vm->pc);
	word oreg = hload(vm, ++vm->pc);
	word address = rload(vm, areg);
	word desired = rload(vm, nreg);
	checkreg(vm, oreg);	/* fault before touching memory */

	word *p = atomicword(vm, address, VMPERM_R | VMPERM_W);
	rstore(vm, oreg, __atomic_exchange_n(p, desired, __ATOMIC_SEQ_CST));
	frlockmem(vm);
}

/* atomic fetch and add; address, amount, old */
static inline __attribute__((always_inline)) void opcode_faddrrr (struct vm *vm) {
	rlockmem(vm);
	word areg = hload(vm, ++vm->pc);
	word nreg = hload(vm, ++vm->pc);
	word oreg = hload(vm, ++vm->pc);
	word address = rload(vm, areg);
	word amount = rload(vm, nreg);
	checkreg(vm, oreg);	/* fault before touching memory */

	word *p = atomicword(vm, address, VMPERM_R | VMPERM_W);
	rstore(vm, oreg, __atomic_fetch_add(p, amount, __ATOMIC_SEQ_CST));
	frlockmem(vm);
}
