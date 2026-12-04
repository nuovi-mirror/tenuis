#include "vm.h"

static inline void modzero (struct vm *vm) {
	vm->error = VMERRFATAL;
	vm->errcode = VMERRCODEMODZERO;
	vm->errmsg = "Modulo by zero!";
	error(vm);
}

static inline void opcode_modrrr (struct vm *vm) {
	rlockmem(vm);
	word reg0 = hload(vm, ++vm->pc);
	word reg1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	frlockmem(vm);
	if (vm->registers[reg1] == 0) { modzero(vm); return; }
	word res = (sword)vm->registers[reg0] % (sword)vm->registers[reg1];
	vm->registers[dst] = res;
}

static inline void opcode_modllr (struct vm *vm) {
	rlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word num1 = hload(vm, ++vm->pc);
	word reg = hload(vm, ++vm->pc);
	frlockmem(vm);
	if (num1 == 0) { modzero(vm); return; }
	word res = (sword)num0 % (sword)num1;
	vm->registers[reg] = res;
}

static inline void opcode_modlrr (struct vm *vm) {
	rlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word reg0 = hload(vm, ++vm->pc);
	word reg = hload(vm, ++vm->pc);
	frlockmem(vm);
	word num1 = vm->registers[reg0];
	if (num1 == 0) { modzero(vm); return; }
	word res = (sword)num0 % (sword)num1;
	vm->registers[reg] = res;
}

static inline void opcode_modllh (struct vm *vm) {
	wlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word num1 = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	if (num1 == 0) { modzero(vm); return; }
	word res = (sword)num0 % (sword)num1;
	hstore(vm, addr, res);
	fwlockmem(vm);
}

static inline void opcode_modlhh (struct vm *vm) {
	wlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word addr0 = hload(vm, ++vm->pc);	
	word addr = hload(vm, ++vm->pc);
	word num1 = hload(vm, addr0);
	if (num1 == 0) { modzero(vm); return; }
	word res = (sword)num0 % (sword)num1;
	hstore(vm, addr, res);
	fwlockmem(vm);
}

static inline void opcode_modhhh (struct vm *vm) {
	wlockmem(vm);
	word addr0 = hload(vm, ++vm->pc);
	word addr1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	word num0 = hload(vm, addr0);
	word num1 = hload(vm, addr1);
	if (num1 == 0) { modzero(vm); return; }
	word res = (sword)num0 % (sword)num1;
	hstore(vm, dst, res);
	fwlockmem(vm);
}

static inline void opcode_modhhr (struct vm *vm) {
	rlockmem(vm);
	word addr0 = hload(vm, ++vm->pc);
	word addr1 = hload(vm, ++vm->pc);
	word dst = hload(vm, ++vm->pc);
	word num0 = hload(vm, addr0);
	word num1 = hload(vm, addr1);
	frlockmem(vm);
	if (num1 == 0) { modzero(vm); return; }
	word res = (sword)num0 % (sword)num1;
	vm->registers[dst] = res;
}

static inline void opcode_modrrh (struct vm *vm) {
	wlockmem(vm);
	word reg0 = hload(vm, ++vm->pc);
	word reg1 = hload(vm, ++vm->pc);
	word addr = hload(vm, ++vm->pc);
	word num0 = vm->registers[reg0];
	word num1 = vm->registers[reg1];
	if (num1 == 0) { modzero(vm); return; }
	word result = (sword)num0 % (sword)num1;
	hstore(vm, addr, result);
	fwlockmem(vm);
}

static inline void opcode_modlhr (struct vm *vm) {
	rlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word addr0 = hload(vm, ++vm->pc);
	word dest = hload(vm, ++vm->pc);
	word num1 = hload(vm, addr0);
	frlockmem(vm);
	if (num1 == 0) { modzero(vm); return; }
	word result = (sword)num0 % (sword)num1;
	vm->registers[dest] = result;
}

static inline void opcode_modlrh (struct vm *vm) {
	wlockmem(vm);
	word num0 = hload(vm, ++vm->pc);
	word reg0 = hload(vm, ++vm->pc);
	word dest = hload(vm, ++vm->pc);
	word num1 = vm->registers[reg0];
	if (num1 == 0) { modzero(vm); return; }
	word result = (sword)num0 % (sword)num1;
	hstore(vm, dest, result);
	fwlockmem(vm);
}
