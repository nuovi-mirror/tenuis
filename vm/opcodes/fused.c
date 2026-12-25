#include "vm.h"
#include "../locks.c"

/* mem[base + index] -> reg */
static inline __attribute__((always_inline)) void opcode_loadxrrr (struct vm *vm) {
	rlockmem(vm);
	word base = hload(vm, ++vm->pc);
	word index = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	word addr = rload(vm, base) + rload(vm, index);
	rstore(vm, dst, hload(vm, addr));
	frlockmem(vm);
}

/* reg -> mem[base + index] */
static inline __attribute__((always_inline)) void opcode_storexrrr (struct vm *vm) {
	wlockmem(vm);
	word src = hload(vm, ++vm->pc);
	word base = hload(vm, ++vm->pc);
	word index = hload(vm, ++vm->pc);
	word value = rload(vm, src);
	word addr = rload(vm, base) + rload(vm, index);
	hstore(vm, addr, value);
	fwlockmem(vm);
}

/* i++; if (i < n) goto label */
#define FLOOPINCR(name, TYPE) \
static inline __attribute__((always_inline)) void opcode_##name (struct vm *vm) { \
	rlockmem(vm); \
	word ireg = hload(vm, ++vm->pc); \
	word nreg = hload(vm, ++vm->pc); \
	word addr = hload(vm, ++vm->pc); \
	frlockmem(vm); \
	word i = rload(vm, ireg) + 1; \
	rstore(vm, ireg, i); \
	if ((TYPE)i < (TYPE)rload(vm, nreg)) vm->pc = addr - 1; \
}

FLOOPINCR(floopincrrl, sword)
FLOOPINCR(floopuincrrl, word)

/* push a, then b. both words are checked before either is written */
static inline __attribute__((always_inline)) void opcode_pushrr (struct vm *vm) {
	wlockmem(vm);
	word areg = hload(vm, ++vm->pc);
	word breg = hload(vm, ++vm->pc);
	word a = rload(vm, areg);
	word sp = spload(vm);
	/* as after "pushr a", b being the stack pointer reads the new one */
	word b = breg == 63 ? sp + 1 : rload(vm, breg);
	hdstore(vm, sp + 1, ((dword)a << 32) | b);
	spstore(vm, sp + 2);
	fwlockmem(vm);
}

/* pop into a, then into b */
static inline __attribute__((always_inline)) void opcode_poprr (struct vm *vm) {
	rlockmem(vm);
	word areg = hload(vm, ++vm->pc);
	word breg = hload(vm, ++vm->pc);
	word sp = spload(vm);
	dword pair = hdload(vm, sp - 1);
	spstore(vm, sp - 2);
	rstore(vm, areg, (word)pair);
	rstore(vm, breg, (word)(pair >> 32));
	frlockmem(vm);
}

/* push the address of the next instruction, then goto label */
static inline __attribute__((always_inline)) void opcode_calll (struct vm *vm) {
	wlockmem(vm);
	word addr = hload(vm, ++vm->pc);
	word sp = spload(vm) + 1;
	hstore(vm, sp, vm->pc + 1);
	spstore(vm, sp);
	fwlockmem(vm);
	vm->pc = addr - 1;
}

/* pop into reg and goto it. jmps does the same without keeping the address */
static inline __attribute__((always_inline)) void opcode_retr (struct vm *vm) {
	rlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	word sp = spload(vm);
	word addr = hload(vm, sp);
	spstore(vm, sp - 1);
	rstore(vm, reg, addr);
	frlockmem(vm);
	vm->pc = addr - 1;
}

/* byte at base + index (a byte address) -> the low byte of reg, as bload does */
static inline __attribute__((always_inline)) void opcode_bloadxrrr (struct vm *vm) {
	rlockmem(vm);
	word base = hload(vm, ++vm->pc);
	word index = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	word addr = rload(vm, base) + rload(vm, index);
	byte data = bread(vm, addr / 4, addr & 3u);
	rstore(vm, dst, (rload(vm, dst) & 0xFFFFFF00u) | data);
	frlockmem(vm);
}

/* low byte of reg -> byte at base + index */
static inline __attribute__((always_inline)) void opcode_bstorexrrr (struct vm *vm) {
	wlockmem(vm);
	word src = hload(vm, ++vm->pc);
	word base = hload(vm, ++vm->pc);
	word index = hload(vm, ++vm->pc);
	byte data = (byte)(rload(vm, src) & 0xFFu);
	word addr = rload(vm, base) + rload(vm, index);
	bwrite(vm, addr / 4, addr & 3u, data);
	fwlockmem(vm);
}

/* double word at base + index (in words) -> double register */
static inline __attribute__((always_inline)) void opcode_dwloadxrrd (struct vm *vm) {
	rlockmem(vm);
	word base = hload(vm, ++vm->pc);
	word index = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	word addr = rload(vm, base) + rload(vm, index);
	dstore(vm, dst, hdload(vm, addr));
	frlockmem(vm);
}

/* double register -> double word at base + index (in words) */
static inline __attribute__((always_inline)) void opcode_dwstorexdrr (struct vm *vm) {
	wlockmem(vm);
	word src = hload(vm, ++vm->pc);
	word base = hload(vm, ++vm->pc);
	word index = hload(vm, ++vm->pc);
	dword value = dload(vm, src);
	word addr = rload(vm, base) + rload(vm, index);
	hdstore(vm, addr, value);
	fwlockmem(vm);
}
