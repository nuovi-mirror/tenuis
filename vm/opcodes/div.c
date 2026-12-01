#include "vm.h"

static inline void divzero (struct vm *vm) {
	vm->error = VMERRFATAL;
	vm->errcode = VMERRCODEDIVZERO;
	vm->errmsg = "Divide by zero!";
	error(vm);
}

static inline void opcode_divrrr (struct vm *vm) {
	rlockmem(vm);
	word reg0 = vm->heap[++vm->pc];
	word reg1 = vm->heap[++vm->pc];
	word dst = vm->heap[++vm->pc];
	frlockmem(vm);
	if (vm->registers[reg1] == 0) { divzero(vm); return; }
	word res = (sword)vm->registers[reg0] / (sword)vm->registers[reg1];
	vm->registers[dst] = res;
}

static inline void opcode_divllr (struct vm *vm) {
	rlockmem(vm);
	word num0 = vm->heap[++vm->pc];
	word num1 = vm->heap[++vm->pc];
	word reg = vm->heap[++vm->pc];
	frlockmem(vm);
	word res = (sword)num0 / (sword)num1;
	vm->registers[reg] = res;
}

static inline void opcode_divlrr (struct vm *vm) {
	rlockmem(vm);
	word num0 = vm->heap[++vm->pc];
	word reg0 = vm->heap[++vm->pc];
	word reg = vm->heap[++vm->pc];
	frlockmem(vm);
	word num1 = vm->registers[reg0];
	word res = (sword)num0 / (sword)num1;
	vm->registers[reg] = res;
}

static inline void opcode_divllh (struct vm *vm) {
	wlockmem(vm);
	word num0 = vm->heap[++vm->pc];
	word num1 = vm->heap[++vm->pc];
	word addr = vm->heap[++vm->pc];
	word res = (sword)num0 / (sword)num1;
	vm->heap[addr] = res;
	fwlockmem(vm);
}

static inline void opcode_divlhh (struct vm *vm) {
	wlockmem(vm);
	word num0 = vm->heap[++vm->pc];
	word addr0 = vm->heap[++vm->pc];	
	word addr = vm->heap[++vm->pc];
	word num1 = vm->heap[addr0];
	word res = (sword)num0 / (sword)num1;
	vm->heap[addr] = res;
	fwlockmem(vm);
}

static inline void opcode_divhhh (struct vm *vm) {
	wlockmem(vm);
	word addr0 = vm->heap[++vm->pc];
	word addr1 = vm->heap[++vm->pc];
	word dst = vm->heap[++vm->pc];
	word num0 = vm->heap[addr0];
	word num1 = vm->heap[addr1];
	word res = (sword)num0 / (sword)num1;
	vm->heap[dst] = res;
	fwlockmem(vm);
}

static inline void opcode_divhhr (struct vm *vm) {
	rlockmem(vm);
	word addr0 = vm->heap[++vm->pc];
	word addr1 = vm->heap[++vm->pc];
	word dst = vm->heap[++vm->pc];
	word num0 = vm->heap[addr0];
	word num1 = vm->heap[addr1];
	frlockmem(vm);
	word res = (sword)num0 / (sword)num1;
	vm->registers[dst] = res;
}

static inline void opcode_divrrh (struct vm *vm) {
	wlockmem(vm);
	word reg0 = vm->heap[++vm->pc];
	word reg1 = vm->heap[++vm->pc];
	word addr = vm->heap[++vm->pc];
	word num0 = vm->registers[reg0];
	word num1 = vm->registers[reg1];
	word result = (sword)num0 / (sword)num1;
	vm->heap[addr] = result;
	fwlockmem(vm);
}

static inline void opcode_divlhr (struct vm *vm) {
	rlockmem(vm);
	word num0 = vm->heap[++vm->pc];
	word addr0 = vm->heap[++vm->pc];
	word dest = vm->heap[++vm->pc];
	word num1 = vm->heap[addr0];
	frlockmem(vm);
	word result = (sword)num0 / (sword)num1;
	vm->registers[dest] = result;
}

static inline void opcode_divlrh (struct vm *vm) {
	wlockmem(vm);
	word num0 = vm->heap[++vm->pc];
	word reg0 = vm->heap[++vm->pc];
	word dest = vm->heap[++vm->pc];
	word num1 = vm->registers[reg0];
	word result = (sword)num0 / (sword)num1;
	vm->heap[dest] = result;
	fwlockmem(vm);
}
