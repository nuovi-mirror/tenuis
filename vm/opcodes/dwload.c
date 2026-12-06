#include "vm.h"
#include "../locks.c"

/* double word (64-bit) loads and stores, see docs/opcodes.txt.
 *
 * a double word in memory is two consecutive words, the high half at the
 * given address and the low half at the next one. there is no alignment
 * requirement. each instruction takes the memory lock once across both
 * words, so another thread never sees a half-written value. */

/* inline (high word, low word) -> double register */
static inline void opcode_dwloadlld (struct vm *vm) {
	rlockmem(vm);
	word hi = hload(vm, ++vm->pc);
	word lo = hload(vm, ++vm->pc);
	word reg = hload(vm, ++vm->pc);
	dstore(vm, reg, ((dword)hi << 32) | lo);
	frlockmem(vm);
}

/* inline (high word, low word) -> memory */
static inline void opcode_dwloadllh (struct vm *vm) {
	wlockmem(vm);
	word hi = hload(vm, ++vm->pc);
	word lo = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	hdstore(vm, addr, ((dword)hi << 32) | lo);
	fwlockmem(vm);
}

/* double register -> double register */
static inline void opcode_dwloaddd (struct vm *vm) {
	rlockmem(vm);
	word reg0 = hload(vm, ++vm->pc);
	word reg1 = hload(vm, ++vm->pc);
	dstore(vm, reg1, dload(vm, reg0));
	frlockmem(vm);
}

/* memory -> double register */
static inline void opcode_dwloadhd (struct vm *vm) {
	rlockmem(vm);
	word addr = hload(vm, ++vm->pc);
	word reg = hload(vm, ++vm->pc);
	dstore(vm, reg, hdload(vm, addr));
	frlockmem(vm);
}

/* double register -> memory */
static inline void opcode_dwloaddh (struct vm *vm) {
	wlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	hdstore(vm, addr, dload(vm, reg));
	fwlockmem(vm);
}

/* memory -> memory. the whole source is read before the destination is
 * written, so overlapping ranges behave like memmove */
static inline void opcode_dwloadhh (struct vm *vm) {
	wlockmem(vm);
	word addr0 = hload(vm, ++vm->pc);
	word addr1 = hload(vm, ++vm->pc);
	dword data = hdload(vm, addr0);
	hdstore(vm, addr1, data);
	fwlockmem(vm);
}

/* memory (address in register) -> double register */
static inline void opcode_dwloadfhird (struct vm *vm) {
	rlockmem(vm);
	word reg0 = hload(vm, ++vm->pc);
	word reg1 = hload(vm, ++vm->pc);
	word addr = rload(vm, reg0);
	dstore(vm, reg1, hdload(vm, addr));
	frlockmem(vm);
}

/* double register -> memory (address in register) */
static inline void opcode_dwloaddfhir (struct vm *vm) {
	wlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	word hreg = hload(vm, ++vm->pc);
	dword value = dload(vm, reg);
	word addr = rload(vm, hreg);
	hdstore(vm, addr, value);
	fwlockmem(vm);
}
