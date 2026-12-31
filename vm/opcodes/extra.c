#include "vm.h"
#include "../locks.c"
#include <string.h>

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

	checkrange(vm, dst, max, VMPERM_W);
	checkperm(vm, dst, max, VMPERM_W);

	for (word i = 0; i < max; i++) hstore(vm, dst + i, value);
	fwlockmem(vm);
}

/* the permissions of the words that count bytes at baddr sit in */
static inline __attribute__((always_inline)) void checkbytes (struct vm *vm, word baddr, word count, byte need) {
	if (count == 0) return;
	checkbrange(vm, baddr, count, need);
	word first = baddr >> 2;
	dword last = ((dword)baddr + count - 1) >> 2;
	checkperm(vm, first, last - first + 1, need);
}

/* the byte operations below work a word at a time. byte 0 of a word is its
 * most significant, so shifts give the same answer on any host. every range
 * has been through checkbytes, so the words are accessed directly */

static inline __attribute__((always_inline)) word *bword (struct vm *vm, word waddr) {
	return &vm->heap[xlate(vm, waddr)];
}

/* up to 4 bytes from baddr, left justified */
static inline __attribute__((always_inline)) word bget (struct vm *vm, word baddr, word k) {
	word pos = baddr & 3u, sh = pos * 8;
	word x = *bword(vm, baddr >> 2) << sh;
	/* only touch the next word if some of the bytes are in it */
	if (pos + k > 4) x |= *bword(vm, (baddr >> 2) + 1) >> (32 - sh);
	return x;
}

/* the top k bytes of a word, k from 1 to 4 */
static inline __attribute__((always_inline)) word topmask (word k) {
	return 0xFFFFFFFFu << (32 - 8 * k);
}

/* write k left justified bytes at baddr. they must not cross a word */
static inline __attribute__((always_inline)) void bput (struct vm *vm, word baddr, word k, word value) {
	word sh = (baddr & 3u) * 8;
	word mask = topmask(k) >> sh;
	word *p = bword(vm, baddr >> 2);
	*p = (*p & ~mask) | ((value >> sh) & mask);
}

/* splits count bytes at baddr into a partial head, whole words and a tail */
static inline __attribute__((always_inline)) void bsplit (word baddr, word count, word *head, word *words, word *tail) {
	word h = (4 - (baddr & 3u)) & 3u;
	if (h > count) h = count;
	*head = h;
	*words = (count - h) >> 2;
	*tail = (count - h) & 3u;
}

/* byte memset */
static inline __attribute__((always_inline)) void opcode_floopbfillrfhirr (struct vm *vm) {
	wlockmem(vm);
	word valreg = hload(vm, ++vm->pc);
	word dstreg = hload(vm, ++vm->pc);
	word maxreg = hload(vm, ++vm->pc);
	word value = (rload(vm, valreg) & 0xFFu) * 0x01010101u;
	word dst = rload(vm, dstreg);
	word max = rload(vm, maxreg);

	checkbytes(vm, dst, max, VMPERM_W);

	word head, words, tail;
	bsplit(dst, max, &head, &words, &tail);

	if (head) bput(vm, dst, head, value);
	word at = (dst + head) >> 2;
	if (!MM_ACTIVE(vm)) {
		for (word i = 0; i < words; i++) vm->heap[at + i] = value;
	} else {
		for (word i = 0; i < words; i++) *bword(vm, at + i) = value;
	}
	if (tail) bput(vm, dst + max - tail, tail, value);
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

	/* chunks follow the destination's words */
	word head, words, tail;
	bsplit(dst, max, &head, &words, &tail);
	word dmid = dst + head, smid = src + head;
	word dend = dst + max - tail, send = src + max - tail;
	int down = dst > src;

	/* the end that goes first */
	if (!down && head) bput(vm, dst, head, bget(vm, src, head));
	if (down && tail) bput(vm, dend, tail, bget(vm, send, tail));

	if (!MM_ACTIVE(vm) && (smid & 3u) == 0) {
		memmove(vm->heap + (dmid >> 2), vm->heap + (smid >> 2), (size_t)words * sizeof(word));
	} else if (down) {
		for (word i = words; i > 0; i--)
			*bword(vm, (dmid >> 2) + i - 1) = bget(vm, smid + 4 * (i - 1), 4);
	} else {
		for (word i = 0; i < words; i++)
			*bword(vm, (dmid >> 2) + i) = bget(vm, smid + 4 * i, 4);
	}

	if (!down && tail) bput(vm, dend, tail, bget(vm, send, tail));
	if (down && head) bput(vm, dst, head, bget(vm, src, head));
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

	word head, words, tail;
	bsplit(a, max, &head, &words, &tail);
	word amid = a + head, bmid = b + head;

	int same = !head || ((bget(vm, a, head) ^ bget(vm, b, head)) & topmask(head)) == 0;
	if (same && tail)
		same = ((bget(vm, a + max - tail, tail) ^ bget(vm, b + max - tail, tail)) & topmask(tail)) == 0;

	if (same && !MM_ACTIVE(vm) && (bmid & 3u) == 0) {
		same = memcmp(vm->heap + (amid >> 2), vm->heap + (bmid >> 2), (size_t)words * sizeof(word)) == 0;
	} else {
		for (word i = 0; same && i < words; i++)
			same = *bword(vm, (amid >> 2) + i) == bget(vm, bmid + 4 * i, 4);
	}
	rstore(vm, destreg, (word)same);
	frlockmem(vm);
}
