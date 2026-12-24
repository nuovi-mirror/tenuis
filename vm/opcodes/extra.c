#include "vm.h"
#include "../locks.c"

#define CMPLIT(name, A, B, FN) \
static inline __attribute__((always_inline)) void opcode_##name (struct vm *vm) { \
	rlockmem(vm); \
	word x = hload(vm, ++vm->pc); \
	word y = hload(vm, ++vm->pc); \
	word rd = hload(vm, ++vm->pc); \
	frlockmem(vm); \
	word res; \
	FN(A, B, &res); \
	rstore(vm, rd, res); \
}

CMPLIT(cmplrr, x, rload(vm, y), wordcmp)
CMPLIT(cmprlr, rload(vm, x), y, wordcmp)
CMPLIT(ucmplrr, x, rload(vm, y), uwordcmp)
CMPLIT(ucmprlr, rload(vm, x), y, uwordcmp)

#define FJMP(name, B, TYPE, OP) \
static inline __attribute__((always_inline)) void opcode_##name (struct vm *vm) { \
	rlockmem(vm); \
	word reg = hload(vm, ++vm->pc); \
	word y = hload(vm, ++vm->pc); \
	word jmp = hload(vm, ++vm->pc); \
	frlockmem(vm); \
	if ((TYPE)rload(vm, reg) OP (TYPE)(B)) vm->pc = jmp - 1; \
}

FJMP(fjmpgrrl, rload(vm, y), sword, >)
FJMP(fjmpgrll, y, sword, >)
FJMP(fjmpgerrl, rload(vm, y), sword, >=)
FJMP(fjmpgerll, y, sword, >=)
FJMP(fjmpugrrl, rload(vm, y), word, >)
FJMP(fjmpugrll, y, word, >)
FJMP(fjmpugerrl, rload(vm, y), word, >=)
FJMP(fjmpugerll, y, word, >=)

static inline __attribute__((always_inline)) void opcode_fjmpnzrl (struct vm *vm) {
	rlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	word jmp = hload(vm, ++vm->pc);
	frlockmem(vm);
	if (rload(vm, reg) != 0) vm->pc = jmp - 1;
}

/* goto addr in memory */
static inline __attribute__((always_inline)) void opcode_jmph (struct vm *vm) {
	rlockmem(vm);
	word addr = hload(vm, ++vm->pc);
	word target = hload(vm, addr);
	frlockmem(vm);
	vm->pc = target - 1;
}

/* spawn thread; sp inline, pc in reg */
static inline __attribute__((always_inline)) void opcode_spawnlr (struct vm *vm) {
	rlockmem(vm);
	word sp = hload(vm, ++vm->pc);
	word reg = hload(vm, ++vm->pc);
	frlockmem(vm);
	vmtnew(vm, sp, rload(vm, reg));
}

static inline __attribute__((always_inline)) void opcode_dwpushd (struct vm *vm) {
	wlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	word sp = spload(vm);
	hdstore(vm, sp + 1, dload(vm, reg));
	spstore(vm, sp + 2);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_dwpopd (struct vm *vm) {
	rlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	word sp = spload(vm);
	dword value = hdload(vm, sp - 1);
	spstore(vm, sp - 2);
	dstore(vm, reg, value);
	frlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_bloadlr (struct vm *vm) {
	rlockmem(vm);
	word value = hload(vm, ++vm->pc);
	word reg = hload(vm, ++vm->pc);
	frlockmem(vm);
	rstore(vm, reg, (rload(vm, reg) & 0xFFFFFF00u) | (value & 0xFFu));
}

static inline __attribute__((always_inline)) void opcode_bloadrr (struct vm *vm) {
	rlockmem(vm);
	word src = hload(vm, ++vm->pc);
	word reg = hload(vm, ++vm->pc);
	frlockmem(vm);
	word value = rload(vm, src);
	rstore(vm, reg, (rload(vm, reg) & 0xFFFFFF00u) | (value & 0xFFu));
}

/* dst[0 .. count) = value */
static inline __attribute__((always_inline)) void opcode_floopfillrfhirr (struct vm *vm) {
	wlockmem(vm);
	word valreg = hload(vm, ++vm->pc);
	word dstreg = hload(vm, ++vm->pc);
	word maxreg = hload(vm, ++vm->pc);
	word value = rload(vm, valreg);
	word dst = rload(vm, dstreg);
	word max = rload(vm, maxreg);

	checkrange(vm, dst, max);
	checkperm(vm, dst, max, VMPERM_W);

	for (word i = 0; i < max; i++) hstore(vm, dst + i, value);
	fwlockmem(vm);
}

/* the permissions of the words that count bytes at baddr sit in */
static inline __attribute__((always_inline)) void checkbytes (struct vm *vm, word baddr, word count, byte need) {
	if (count == 0) return;
	checkbrange(vm, baddr, count);
	word first = baddr >> 2;
	dword last = ((dword)baddr + count - 1) >> 2;
	checkperm(vm, first, last - first + 1, need);
}

/* byte memset */
static inline __attribute__((always_inline)) void opcode_floopbfillrfhirr (struct vm *vm) {
	wlockmem(vm);
	word valreg = hload(vm, ++vm->pc);
	word dstreg = hload(vm, ++vm->pc);
	word maxreg = hload(vm, ++vm->pc);
	byte value = (byte)rload(vm, valreg);
	word dst = rload(vm, dstreg);
	word max = rload(vm, maxreg);

	checkbytes(vm, dst, max, VMPERM_W);

	for (word i = 0; i < max; i++) bwrites(vm, dst + i, value);
	fwlockmem(vm);
}

/* byte memmove: overlapping ranges are copied correctly */
static inline __attribute__((always_inline)) void opcode_floopbcopyfhirfhirr (struct vm *vm) {
	wlockmem(vm);
	word srcreg = hload(vm, ++vm->pc);
	word dstreg = hload(vm, ++vm->pc);
	word maxreg = hload(vm, ++vm->pc);
	word src = rload(vm, srcreg);
	word dst = rload(vm, dstreg);
	word max = rload(vm, maxreg);

	checkbytes(vm, src, max, VMPERM_R);
	checkbytes(vm, dst, max, VMPERM_W);

	if (dst > src) {
		for (word i = max; i > 0; i--) bwrites(vm, dst + i - 1, breads(vm, src + i - 1));
	} else {
		for (word i = 0; i < max; i++) bwrites(vm, dst + i, breads(vm, src + i));
	}
	fwlockmem(vm);
}

/* 1 if the two byte ranges match, else 0 */
static inline __attribute__((always_inline)) void opcode_floopbeqlfhirfhirrr (struct vm *vm) {
	rlockmem(vm);
	word areg = hload(vm, ++vm->pc);
	word breg = hload(vm, ++vm->pc);
	word maxreg = hload(vm, ++vm->pc);
	word destreg = hload(vm, ++vm->pc);
	word a = rload(vm, areg);
	word b = rload(vm, breg);
	word max = rload(vm, maxreg);

	checkbytes(vm, a, max, VMPERM_R);
	checkbytes(vm, b, max, VMPERM_R);

	word i = 0;
	while (i < max && breads(vm, a + i) == breads(vm, b + i)) i++;
	rstore(vm, destreg, i == max);
	frlockmem(vm);
}
