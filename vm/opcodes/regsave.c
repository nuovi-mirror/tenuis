#include "vm.h"
#include "../locks.c"

/* returns how many registers the range holds */
static inline __attribute__((always_inline)) word regcount (struct vm *vm, word first, word last, int dbl) {
	if (dbl) {
		checkdreg(vm, first);
		checkdreg(vm, last);
	} else {
		checkreg(vm, first);
		checkreg(vm, last);
	}
	if (first > last) {
		vm->error = VMERRFATAL;
		vm->errcode = dbl ? VMERRCODEINVALDREG : VMERRCODEINVALREG;
		faultargs(vm, first, dbl ? 0 : VMREGBADRANGE, 0);
		vm->errmsg = "Invalid Register Range!";
		error(vm);
		return 0;
	}
	/* a restricted register in the middle must fault before anything moves */
	if (!dbl) for (word r = first + 1; r < last; r++) checkreg(vm, r);
	return last - first + 1;
}

/* the whole block is checked before anything is moved */
static inline __attribute__((always_inline)) void regblock (struct vm *vm, word addr, word words, byte need) {
	checkrange(vm, addr, words, need);
	checkperm(vm, addr, words, need);
}

static inline __attribute__((always_inline)) void regsave (struct vm *vm, word first, word n, word addr) {
	for (word i = 0; i < n; i++) hstore(vm, addr + i, rload(vm, first + i));
}

/* keepsp leaves r63 alone, so that a stack restore is not derailed by it */
static inline __attribute__((always_inline)) void regrest (struct vm *vm, word first, word n, word addr, int keepsp) {
	for (word i = 0; i < n; i++) {
		word value = hload(vm, addr + i);
		if (!(keepsp && first + i == 63)) rstore(vm, first + i, value);
	}
}

static inline __attribute__((always_inline)) void dregsave (struct vm *vm, word first, word n, word addr) {
	for (word i = 0; i < n; i++) hdstore(vm, addr + 2 * i, dload(vm, first + i));
}

static inline __attribute__((always_inline)) void dregrest (struct vm *vm, word first, word n, word addr) {
	for (word i = 0; i < n; i++) dstore(vm, first + i, hdload(vm, addr + 2 * i));
}

#define SAVES(name, DBL, SIZE, FN) \
static inline __attribute__((always_inline)) void opcode_##name (struct vm *vm) { \
	wlockmem(vm); \
	word first = hload(vm, ++vm->pc); \
	word last = hload(vm, ++vm->pc); \
	word n = regcount(vm, first, last, DBL); \
	word sp = spload(vm); \
	regblock(vm, sp + 1, n * SIZE, VMPERM_W); \
	FN(vm, first, n, sp + 1); \
	spstore(vm, sp + n * SIZE); \
	fwlockmem(vm); \
}

#define RESTS(name, DBL, SIZE, ...) \
static inline __attribute__((always_inline)) void opcode_##name (struct vm *vm) { \
	rlockmem(vm); \
	word first = hload(vm, ++vm->pc); \
	word last = hload(vm, ++vm->pc); \
	word n = regcount(vm, first, last, DBL); \
	word base = spload(vm) - n * SIZE; \
	regblock(vm, base + 1, n * SIZE, VMPERM_R); \
	__VA_ARGS__; \
	spstore(vm, base); \
	frlockmem(vm); \
}

SAVES(savesll, 0, 1, regsave)
RESTS(restsll, 0, 1, regrest(vm, first, n, base + 1, 1))
SAVES(dwsavesll, 1, 2, dregsave)
RESTS(dwrestsll, 1, 2, dregrest(vm, first, n, base + 1))

#define ADDR_l(x) (x)
#define ADDR_r(x) rload(vm, (x))

#define HEAP(name, A, DBL, SIZE, LOCK, UNLOCK, NEED, ...) \
static inline __attribute__((always_inline)) void opcode_##name (struct vm *vm) { \
	LOCK(vm); \
	word first = hload(vm, ++vm->pc); \
	word last = hload(vm, ++vm->pc); \
	word x = hload(vm, ++vm->pc); \
	word n = regcount(vm, first, last, DBL); \
	word addr = ADDR_##A(x); \
	regblock(vm, addr, n * SIZE, NEED); \
	__VA_ARGS__; \
	UNLOCK(vm); \
}

#define HEAPSET(A) \
	HEAP(savehll##A, A, 0, 1, wlockmem, fwlockmem, VMPERM_W, regsave(vm, first, n, addr)) \
	HEAP(resthll##A, A, 0, 1, rlockmem, frlockmem, VMPERM_R, regrest(vm, first, n, addr, 0)) \
	HEAP(dwsavehll##A, A, 1, 2, wlockmem, fwlockmem, VMPERM_W, dregsave(vm, first, n, addr)) \
	HEAP(dwresthll##A, A, 1, 2, rlockmem, frlockmem, VMPERM_R, dregrest(vm, first, n, addr))

HEAPSET(l)
HEAPSET(r)
