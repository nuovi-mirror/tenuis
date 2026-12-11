#include "vm.h"
#include "../locks.c"

/* byte memory -> byte memory */
static inline __attribute__((always_inline)) void opcode_bloadhh (struct vm *vm) {
	wlockmem(vm);
	word addr0 = hload(vm, ++vm->pc);
	word addr1 = hload(vm, ++vm->pc);
	word index0 = addr0 / 4;
	word pos0 = addr0 & 3u;
	word index1 = addr1 / 4;
	word pos1 = addr1 & 3u;
	byte data = bread(vm, index0, pos0);
	bwrite(vm, index1, pos1, data);
	fwlockmem(vm);
}

/* lsb of word inline -> byte memory */
static inline __attribute__((always_inline)) void opcode_bloadlh (struct vm *vm) {
	wlockmem(vm);
	word value = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	byte data = (byte)(value & 0xFFu);
	word index = addr / 4;
	word pos = addr & 3u;
	bwrite(vm, index, pos, data);
	fwlockmem(vm);
}

/* lsb of register -> byte memory */
static inline __attribute__((always_inline)) void opcode_bloadrh (struct vm *vm) {
	wlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	byte data = (byte)(rload(vm, reg) & 0xFFu);
	word index = addr / 4;
	word pos = addr & 3u;
	bwrite(vm, index, pos, data);
	fwlockmem(vm);
}

/* byte memory -> lsb of register */
static inline __attribute__((always_inline)) void opcode_bloadhr (struct vm *vm) {
	rlockmem(vm);
	word addr = hload(vm, ++vm->pc);
	word reg = hload(vm, ++vm->pc);
	word index = addr / 4;
	word pos = addr & 3u;
	word data = bread(vm, index, pos);
	rstore(vm, reg, (rload(vm, reg) & 0xFFFFFF00u) | data);
	frlockmem(vm);
}

/* byte memory (address in register) -> lsb of register */
static inline __attribute__((always_inline)) void opcode_bloadfhirr (struct vm *vm) {
	rlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	word addr = rload(vm, reg);
	word store = hload(vm, ++vm->pc);

	word index = addr / 4;
	word pos = addr & 3u;

	byte data = bread(vm, index, pos);
	rstore(vm, store, (rload(vm, store) & 0xFFFFFF00u) | data);

	frlockmem(vm);
}

/* lsb of register -> byte memory (address in register) */
static inline __attribute__((always_inline)) void opcode_bloadrfhir (struct vm *vm) {
	wlockmem(vm);
	word reg = hload(vm, ++vm->pc);
	word hreg = hload(vm, ++vm->pc);

	byte data = (byte)(rload(vm, reg) & 0xFFu);
	word addr = rload(vm, hreg);

	word index = addr / 4;
	word pos = addr & 3u;

	bwrite(vm, index, pos, data);
	fwlockmem(vm);
}
