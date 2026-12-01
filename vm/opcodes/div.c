#include "vm.h"

static inline void divzero (struct vm *vm) {
	vm->error = VMERRFATAL;
	vm->errcode = VMERRCODEDIVZERO;
	vm->errmsg = "Divide by zero!";
	error(vm);
}

static inline void opcode_divrrr (struct vm *vm) {
	rlockmem(vm);
	word reg0 = hload(vm, ++vm->pc);
	word reg1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	frlockmem(vm);
	if (vm->registers[reg1] == 0) { divzero(vm); return; }
	word res = (sword)vm->registers[reg0] / (sword)vm->registers[reg1];
	vm->registers[dst] = res;
}

static inline void opcode_divllr (struct vm *vm) {
	rlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word num1 = hload(vm, ++vm->pc);
	word reg = hload(vm, ++vm->pc);
	frlockmem(vm);
	if (num1 == 0) { divzero(vm); return; }
	word res = (sword)num0 / (sword)num1;
	vm->registers[reg] = res;
}

static inline void opcode_divlrr (struct vm *vm) {
	rlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word reg0 = hload(vm, ++vm->pc);
	word reg = hload(vm, ++vm->pc);
	frlockmem(vm);
	word num1 = vm->registers[reg0];
	if (num1 == 0) { divzero(vm); return; }
	word res = (sword)num0 / (sword)num1;
	vm->registers[reg] = res;
}

static inline void opcode_divllh (struct vm *vm) {
	wlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word num1 = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	if (num1 == 0) { divzero(vm); return; }
	word res = (sword)num0 / (sword)num1;
	vm->heap[addr] = res;
	fwlockmem(vm);
}

static inline void opcode_divlhh (struct vm *vm) {
	wlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word addr0 = hload(vm, ++vm->pc);	
	word addr = hload(vm, ++vm->pc);
	word num1 = hload(vm, addr0);
	if (num1 == 0) { divzero(vm); return; }
	word res = (sword)num0 / (sword)num1;
	hstore(vm, addr, res);
	fwlockmem(vm);
}

static inline void opcode_divhhh (struct vm *vm) {
	wlockmem(vm);
	word addr0 = hload(vm, ++vm->pc);
	word addr1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	word num0 = hload(vm, addr0);
	word num1 = hload(vm, addr1);
	if (num1 == 0) { divzero(vm); return; }
	word res = (sword)num0 / (sword)num1;
	hstore(vm, dst, res);
	fwlockmem(vm);
}

static inline void opcode_divhhr (struct vm *vm) {
	rlockmem(vm);
	word addr0 = hload(vm, ++vm->pc);
	word addr1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	word num0 = hload(vm, addr0);
	word num1 = hload(vm, addr1);
	frlockmem(vm);
	if (num1 == 0) { divzero(vm); return; }
	word res = (sword)num0 / (sword)num1;
	vm->registers[dst] = res;
}

static inline void opcode_divrrh (struct vm *vm) {
	wlockmem(vm);
	word reg0 = hload(vm, ++vm->pc);
	word reg1 = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	word num0 = vm->registers[reg0];
	word num1 = vm->registers[reg1];
	if (num1 == 0) { divzero(vm); return; }
	word result = (sword)num0 / (sword)num1;
	hstore(vm, addr, result);
	fwlockmem(vm);
}

static inline void opcode_divlhr (struct vm *vm) {
	rlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word addr0 = hload(vm, ++vm->pc);
	word dest = hload(vm, ++vm->pc);
	word num1 = hload(vm, addr0);
	frlockmem(vm);
	if (num1 == 0) { divzero(vm); return; }
	word result = (sword)num0 / (sword)num1;
	vm->registers[dest] = result;
}

static inline void opcode_divlrh (struct vm *vm) {
	wlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word reg0 = hload(vm, ++vm->pc);
	word dest = hload(vm, ++vm->pc);
	word num1 = vm->registers[reg0];
	if (num1 == 0) { divzero(vm); return; }
	word result = (sword)num0 / (sword)num1;
	hstore(vm, dest, result);
	fwlockmem(vm);
}
