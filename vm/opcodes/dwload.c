#include "vm.h"
#include "../locks.c"

/* inline (high word, low word) -> double register */
static inline __attribute__((always_inline)) void opcode_dwloadlld (struct vm *vm) {
	rlockmem(vm);
	word hi = hload(vm, ++vm->pc);
	word lo = hload(vm, ++vm->pc);
	word reg = hload(vm, ++vm->pc);
	dstore(vm, reg, ((dword)hi << 32) | lo);
	frlockmem(vm);
}

/* inline (high word, low word) -> memory */
static inline __attribute__((always_inline)) void opcode_dwloadllh (struct vm *vm) {
	wlockmem(vm);
	word hi = hload(vm, ++vm->pc);
	word lo = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	hdstore(vm, addr, ((dword)hi << 32) | lo);
	fwlockmem(vm);
}

/* double register -> double register */
static inline __attribute__((always_inline)) void opcode_dwloaddd (struct vm *vm) {
	rlockmem(vm);
	word reg0 = hload(vm, ++vm->pc);
	word reg1 = hload(vm, ++vm->pc);
	dstore(vm, reg1, dload(vm, reg0));
	frlockmem(vm);
}

/* memory -> double register */
static inline __attribute__((always_inline)) void opcode_dwloadhd (struct vm *vm) {
	rlockmem(vm);
	word addr = hload(vm, ++vm->pc);
	word reg = hload(vm, ++vm->pc);
	dstore(vm, reg, hdload(vm, addr));
	frlockmem(vm);
}

/* double register -> memory */
static inline __attribute__((always_inline)) void opcode_dwloaddh (struct vm *vm) {
	wlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	hdstore(vm, addr, dload(vm, reg));
	fwlockmem(vm);
}

/* memory -> memory. the whole source is read before the destination is
 * written, so overlapping ranges behave like memmove */
static inline __attribute__((always_inline)) void opcode_dwloadhh (struct vm *vm) {
	wlockmem(vm);
	word addr0 = hload(vm, ++vm->pc);
	word addr1 = hload(vm, ++vm->pc);
	dword data = hdload(vm, addr0);
	hdstore(vm, addr1, data);
	fwlockmem(vm);
}

/* memory (address in register) -> double register */
static inline __attribute__((always_inline)) void opcode_dwloadfhird (struct vm *vm) {
	rlockmem(vm);
	word reg0 = hload(vm, ++vm->pc);
	word reg1 = hload(vm, ++vm->pc);
	word addr = rload(vm, reg0);
	dstore(vm, reg1, hdload(vm, addr));
	frlockmem(vm);
}

/* double register -> memory (address in register) */
static inline __attribute__((always_inline)) void opcode_dwloaddfhir (struct vm *vm) {
	wlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	word hreg = hload(vm, ++vm->pc);
	dword value = dload(vm, reg);
	word addr = rload(vm, hreg);
	hdstore(vm, addr, value);
	fwlockmem(vm);
}

/* double register -> word register: the low word, the high word is dropped */
static inline __attribute__((always_inline)) void opcode_dwloaddr (struct vm *vm) {
	rlockmem(vm);
	word reg0 = hload(vm, ++vm->pc);
	word reg1 = hload(vm, ++vm->pc);
	frlockmem(vm);
	rstore(vm, reg1, (word)dload(vm, reg0));
}

/* word register -> double register: zero extended */
static inline __attribute__((always_inline)) void opcode_dwloadrd (struct vm *vm) {
	rlockmem(vm);
	word reg0 = hload(vm, ++vm->pc);
	word reg1 = hload(vm, ++vm->pc);
	frlockmem(vm);
	dstore(vm, reg1, (dword)rload(vm, reg0));
}

/* double register -> two word registers, high word first. if both
 * destinations are the same register the low word is what is left in it */
static inline __attribute__((always_inline)) void opcode_dwloaddrr (struct vm *vm) {
	rlockmem(vm);
	word reg0 = hload(vm, ++vm->pc);
	word hi = hload(vm, ++vm->pc);
	word lo = hload(vm, ++vm->pc);
	frlockmem(vm);
	dword value = dload(vm, reg0);
	rstore(vm, hi, (word)(value >> 32));
	rstore(vm, lo, (word)value);
}

/* two word registers (high word, low word) -> double register */
static inline __attribute__((always_inline)) void opcode_dwloadrrd (struct vm *vm) {
	rlockmem(vm);
	word hi = hload(vm, ++vm->pc);
	word lo = hload(vm, ++vm->pc);
	word reg = hload(vm, ++vm->pc);
	frlockmem(vm);
	dword value = ((dword)rload(vm, hi) << 32) | rload(vm, lo);
	dstore(vm, reg, value);
}
