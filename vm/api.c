#include <stdlib.h>
#include "vm.h"
#include "tenuis.h"

int tenuis_init (struct vm *vm, const char *program, unsigned long long programsize) {
	if (vm == NULL) return TENUIS_ERRCODE_INVALUSE;
	if (program == NULL) return TENUIS_ERRCODE_INVALUSE;
	if (programsize == 0) return TENUIS_ERRCODE_INVALUSE;

	memset(vm, 0, sizeof(struct vm));

	int jret = setjmp(vm->exit);
	if (jret == 0) proginit(vm, program, programsize);
	else return TENUIS_ERRCODE_INTERNAL;
	return TENUIS_ERRCODE_NOERR;
}

int tenuis_start (struct vm *vm) {
	if (vm == NULL) return TENUIS_ERRCODE_INVALUSE;
	if (vm->heap == NULL) return TENUIS_ERRCODE_INVALUSE;
	if (vm->interrupts == NULL) return TENUIS_ERRCODE_INVALUSE;
	int jret = setjmp(vm->exit);
	if (jret == 0) interpret(vm);
	return TENUIS_ERRCODE_NOERR;
}

int tenuis_destroy (struct vm *vm) {
	if (vm == NULL) return TENUIS_ERRCODE_INVALUSE;
	vfsfree(vm->vfs);
	free(vm->heap);
	free(vm->interrupts);
	for (int p = 0; p < VMNPERMS; p++) free(vm->perms[p]);
	for (int p = 0; p < 3; p++) free(vm.uperms[p]);
	return TENUIS_ERRCODE_NOERR;
}

int tenuis_intadd (struct vm *vm, int interrupt, tenuis_interrupt function) {
	if (vm == NULL) return TENUIS_ERRCODE_INVALUSE;
	if (function == NULL) return TENUIS_ERRCODE_INVALUSE;

	vm->interrupts[interrupt] = function;
	return TENUIS_ERRCODE_NOERR;
}

int tenuis_intdel (struct vm *vm, int interrupt) {
	if (vm == NULL) return TENUIS_ERRCODE_INVALUSE;
	vm->interrupts[interrupt] = NULL;
	return TENUIS_ERRCODE_NOERR;
}

int tenuis_initadd_default (struct vm *vm) {
	if (vm == NULL) return TENUIS_ERRCODE_INVALUSE;
	intinit(vm);
	return TENUIS_ERRCODE_NOERR;
}
