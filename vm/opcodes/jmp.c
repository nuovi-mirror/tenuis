#include <string.h>
#include "vm.h"
#include "../locks.c"

/* pop an address and goto it; returns from a timer handler without a register */
static inline __attribute__((always_inline)) void opcode_jmps (struct vm *vm) {
	rlockmem(vm);
	word sp = spload(vm);
	word addr = hload(vm, sp);
	frlockmem(vm);
	spstore(vm, sp - 1);
	vm->pc = addr - 1;
}

/* goto inline */
static inline __attribute__((always_inline)) void opcode_jmpl (struct vm *vm) {
	rlockmem(vm);
	word addr = hload(vm, ++vm->pc);
	frlockmem(vm);
	vm->pc = addr - 1;
}

/* goto addr in register */
static inline __attribute__((always_inline)) void opcode_jmpr (struct vm *vm) {
	rlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	frlockmem(vm);
	vm->pc = rload(vm, reg) - 1;
}

/* goto addr in register if packed status code in register marks equality */
static inline __attribute__((always_inline)) void opcode_jmperr (struct vm *vm) {
	rlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	word jmp = hload(vm, ++vm->pc);
	frlockmem(vm);
	unsigned int bit = checkbit(rload(vm, reg), 0);
	if (bit == 1) vm->pc = rload(vm, jmp) - 1;
}

/* goto addr literal if packed status code in register marks equality */
static inline __attribute__((always_inline)) void opcode_jmperl (struct vm *vm) {
	rlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	word jmp = hload(vm, ++vm->pc);
	frlockmem(vm);
	unsigned int bit = checkbit(rload(vm, reg), 0);
	if (bit == 1) vm->pc = jmp - 1;
}

/* goto addr in memory if packed status code in register marks equality */
static inline __attribute__((always_inline)) void opcode_jmperh (struct vm *vm) {
	rlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	word jmp = hload(vm, ++vm->pc);
	unsigned int bit = checkbit(rload(vm, reg), 0);
	if (bit == 1) vm->pc = hload(vm, jmp) - 1;
	frlockmem(vm);
}

/* goto addr in register if packed status code in register marks !equality */
static inline __attribute__((always_inline)) void opcode_jmpnerr (struct vm *vm) {
	rlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	word jmp = hload(vm, ++vm->pc);
	frlockmem(vm);
	unsigned int bit = checkbit(rload(vm, reg), 1);
	if (bit == 1) vm->pc = rload(vm, jmp) - 1;
}

/* goto addr literal if packed status code in register marks !equality */
static inline __attribute__((always_inline)) void opcode_jmpnerl (struct vm *vm) {
	rlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	word jmp = hload(vm, ++vm->pc);
	frlockmem(vm);
	unsigned int bit = checkbit(rload(vm, reg), 1);
	if (bit == 1) vm->pc = jmp - 1;
}

/* goto addr in memory if packed status code in register marks !equality */
static inline __attribute__((always_inline)) void opcode_jmpnerh (struct vm *vm) {
	rlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	word jmp = hload(vm, ++vm->pc);
	unsigned int bit = checkbit(rload(vm, reg), 1);
	if (bit == 1) vm->pc = hload(vm, jmp) - 1;
	frlockmem(vm);
}

/* goto addr in register if packed status code in register marks l > r */
static inline __attribute__((always_inline)) void opcode_jmpgrr (struct vm *vm) {
	rlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	word jmp = hload(vm, ++vm->pc);
	frlockmem(vm);
	unsigned int bit = checkbit(rload(vm, reg), 2);
	if (bit == 1) vm->pc = rload(vm, jmp) - 1;
}

/* goto addr literal if packed status code in register marks l > r */
static inline __attribute__((always_inline)) void opcode_jmpgrl (struct vm *vm) {
	rlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	word jmp = hload(vm, ++vm->pc);
	frlockmem(vm);
	unsigned int bit = checkbit(rload(vm, reg), 2);
	if (bit == 1) vm->pc = jmp - 1;
}

/* goto addr in memory if packed status code in register marks l > r */
static inline __attribute__((always_inline)) void opcode_jmpgrh (struct vm *vm) {
	rlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	word jmp = hload(vm, ++vm->pc);
	unsigned int bit = checkbit(rload(vm, reg), 2);
	if (bit == 1) vm->pc = hload(vm, jmp) - 1;
	frlockmem(vm);
}

/* goto addr in register if packed status code in register marks l >= r */
static inline __attribute__((always_inline)) void opcode_jmpgerr (struct vm *vm) {
	rlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	word jmp = hload(vm, ++vm->pc);
	frlockmem(vm);
	unsigned int bit = checkbit(rload(vm, reg), 6);
	if (bit == 1) vm->pc = rload(vm, jmp) - 1;
}

/* goto addr literal if packed status code in register marks l >= r */
static inline __attribute__((always_inline)) void opcode_jmpgerl (struct vm *vm) {
	rlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	word jmp = hload(vm, ++vm->pc);
	frlockmem(vm);
	unsigned int bit = checkbit(rload(vm, reg), 6);
	if (bit == 1) vm->pc = jmp - 1;
}

/* goto addr in memory if packed status code in register marks l >= r */
static inline __attribute__((always_inline)) void opcode_jmpgerh (struct vm *vm) {
	rlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	word jmp = hload(vm, ++vm->pc);
	unsigned int bit = checkbit(rload(vm, reg), 6);
	if (bit == 1) vm->pc = hload(vm, jmp) - 1;
	frlockmem(vm);
}

/* fused compare and jump if reg is zero to literal address */
static inline __attribute__((always_inline)) void opcode_fjmpzrl (struct vm *vm) {
	rlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	word jmp = hload(vm, ++vm->pc);
	word value = rload(vm, reg);
	if (value == 0) vm->pc = jmp - 1;
	frlockmem(vm);
}

/* fused compare and jump if reg does not equal reg to literal address */
static inline __attribute__((always_inline)) void opcode_fjmpnerrl (struct vm *vm) {
	rlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	word reg2 = hload(vm, ++vm->pc);
	word jmp = hload(vm, ++vm->pc);
	frlockmem(vm);
	word num0 = rload(vm, reg);
	word num1 = rload(vm, reg2);
	if (num0 != num1) vm->pc = jmp - 1;
}

/* fused compare and jump if reg equals reg to literal address */
static inline __attribute__((always_inline)) void opcode_fjmperrl (struct vm *vm) {
	rlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	word reg2 = hload(vm, ++vm->pc);
	word jmp = hload(vm, ++vm->pc);
	frlockmem(vm);
	word num0 = rload(vm, reg);
	word num1 = rload(vm, reg2);
	if (num0 == num1) vm->pc = jmp - 1;
}

/* fused compare and jump if reg equals literal to literal address */
static inline __attribute__((always_inline)) void opcode_fjmperll (struct vm *vm) {
	rlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	word num1 = hload(vm, ++vm->pc);
	word jmp = hload(vm, ++vm->pc);
	frlockmem(vm);
	word num0 = rload(vm, reg);
	if (num0 == num1) vm->pc = jmp - 1;
}

/* fused compare and jump if reg !equal literal to literal address */
static inline __attribute__((always_inline)) void opcode_fjmpnerll (struct vm *vm) {
	rlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	word num1 = hload(vm, ++vm->pc);
	word jmp = hload(vm, ++vm->pc);
	frlockmem(vm);
	word num0 = rload(vm, reg);
	if (num0 != num1) vm->pc = jmp - 1;
}

/* fused decrement and jump if not zero */
static inline __attribute__((always_inline)) void opcode_loopnzrl (struct vm *vm) {
	rlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	frlockmem(vm);
	word left = rload(vm, reg) - 1;
	rstore(vm, reg, left);
	if (left != 0) vm->pc = addr - 1;
	/* XXX so GCC cannot make this a conditional move on pc */
	else __asm__ volatile ("");
}

/* copy max words from src to dst, as memmove does */
static inline __attribute__((always_inline)) void opcode_floopcopyfhirfhirr (struct vm *vm) {
	wlockmem(vm);
	word srcdptr = hload(vm, ++vm->pc);
	word dstdptr = hload(vm, ++vm->pc);
	word maxreg = hload(vm, ++vm->pc);
	word max = rload(vm, maxreg);
	word srcptr = rload(vm, srcdptr);
	word dstptr = rload(vm, dstdptr);

	/* check both ranges once; we would have faulted if they were
	 * invalid, so the copy itself needs no checks */
	checkrange(vm, srcptr, max, VMPERM_R);
	checkrange(vm, dstptr, max, VMPERM_W);
	checkperm(vm, srcptr, max, VMPERM_R);
	checkperm(vm, dstptr, max, VMPERM_W);

	/* both ranges were validated by checkrange() above, so the raw
	 * accesses below are in bounds. with a memory map the ranges are
	 * virtual and may not be in one piece physically */
	/* overlap safe: when dst starts inside src, copy from the top down.
	 * with a map this is judged by virtual address */
	if (!MM_ACTIVE(vm)) {
		memmove(vm->heap + dstptr, vm->heap + srcptr, (size_t)max * sizeof(word));
	} else if (dstptr > srcptr && dstptr - srcptr < max) {
		for (word i = max; i > 0; i--)
			hstore(vm, dstptr + i - 1, hload(vm, srcptr + i - 1));
	} else {
		mm_copy(vm, dstptr, srcptr, max);
	}

	fwlockmem(vm);
}

/* looped memory compare */
static inline __attribute__((always_inline)) void opcode_floopeqlfhirfhirrr (struct vm *vm) {
	rlockmem(vm);
	word srcdptr = hload(vm, ++vm->pc);
	word dstdptr = hload(vm, ++vm->pc);
	word maxreg = hload(vm, ++vm->pc);
	word destreg = hload(vm, ++vm->pc);
	word max = rload(vm, maxreg);
	word srcptr = rload(vm, srcdptr);
	word dstptr = rload(vm, dstdptr);

	/* same deal as the opcode above me */
	checkrange(vm, srcptr, max, VMPERM_R);
	checkrange(vm, dstptr, max, VMPERM_R);
	checkperm(vm, srcptr, max, VMPERM_R);
	checkperm(vm, dstptr, max, VMPERM_R);

	rstore(vm, destreg, MM_ACTIVE(vm) ? mm_equal(vm, srcptr, dstptr, max)
		: memcmp(vm->heap + srcptr, vm->heap + dstptr, (size_t)max * sizeof(word)) == 0);
	frlockmem(vm);
}
