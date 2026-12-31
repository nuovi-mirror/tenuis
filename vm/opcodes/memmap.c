static inline __attribute__((always_inline)) void mmstaffonly (struct vm *vm) {
	if (VM_USER(vm)) {
		vm->error = VMERRFATAL;
		vm->errcode = VMERRCODEMALFORMEDINPUT;
		faultargs(vm, VMBADMODE, 0, 0);
		vm->errmsg = "memory map in user mode!";
		error(vm);
	}
}

/* memmaprrr virt, phys, count; virt-virt+count -> phys-phys+count
 * mapping it onto itself removes it */
static inline __attribute__((always_inline)) void opcode_memmaprrr (struct vm *vm) {
	rlockmem(vm);
	word reg0 = hload(vm, ++vm->pc);
	word reg1 = hload(vm, ++vm->pc);
	word reg2 = hload(vm, ++vm->pc);
	frlockmem(vm);

	mmstaffonly(vm);

	word virt = rload(vm, reg0);
	word phys = rload(vm, reg1);
	word count = rload(vm, reg2);

	mm_map(vm, virt, count, phys);
}

/* memmapsl id / memmapsr reg: keep a copy of the current map as map id */
static inline __attribute__((always_inline)) void opcode_memmapsl (struct vm *vm) {
	rlockmem(vm);
	word id = hload(vm, ++vm->pc);
	frlockmem(vm);

	mmstaffonly(vm);
	mm_save(vm, id);
}

static inline __attribute__((always_inline)) void opcode_memmapsr (struct vm *vm) {
	rlockmem(vm);
	word reg0 = hload(vm, ++vm->pc);
	frlockmem(vm);

	mmstaffonly(vm);
	mm_save(vm, rload(vm, reg0));
}

/* memmaprl id / memmaprr reg: make the current map a copy of map id. the
 * next instruction is fetched under the new map */
static inline __attribute__((always_inline)) void opcode_memmaprl (struct vm *vm) {
	rlockmem(vm);
	word id = hload(vm, ++vm->pc);
	frlockmem(vm);

	mmstaffonly(vm);
	mm_restore(vm, id);
}

static inline __attribute__((always_inline)) void opcode_memmaprr (struct vm *vm) {
	rlockmem(vm);
	word reg0 = hload(vm, ++vm->pc);
	frlockmem(vm);

	mmstaffonly(vm);
	mm_restore(vm, rload(vm, reg0));
}
