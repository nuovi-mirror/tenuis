#include <string.h>
#include "vm.h"
#include "tenuis.h"

int tenuis_init (tenuis *vm, const char *program, unsigned long long programsize) {
	if (vm == NULL) return TENUIS_ERRCODE_INVALUSE;
	if (program == NULL) return TENUIS_ERRCODE_INVALUSE;
	if (programsize == 0) return TENUIS_ERRCODE_INVALUSE;

	memset(vm, 0, sizeof(tenuis));

	int jret = setjmp(vm->exit);
	if (jret == 0) proginit(vm, program, programsize);
	else return TENUIS_ERRCODE_INTERNAL;
	return TENUIS_ERRCODE_NOERR;
}

int tenuis_start (tenuis *vm) {
	if (vm == NULL) return TENUIS_ERRCODE_INVALUSE;
	if (vm->heap == NULL) return TENUIS_ERRCODE_INVALUSE;
	if (vm->interrupts == NULL) return TENUIS_ERRCODE_INVALUSE;
	int jret = setjmp(vm->exit);
	if (jret == 0) interpret(vm);
	return vm->errcode;
}

int tenuis_destroy (tenuis *vm) {
	if (vm == NULL) return TENUIS_ERRCODE_INVALUSE;
	vfsfree(vm->vfs);
	free(vm->heap);
	free(vm->interrupts);
	for (int p = 0; p < VMNPERMS; p++) free(vm->perms[p]);
	for (int p = 0; p < 3; p++) free(vm->uperms[p]);
	return TENUIS_ERRCODE_NOERR;
}

int tenuis_intadd (tenuis *vm, int interrupt, tenuis_interrupt function) {
	if (vm == NULL) return TENUIS_ERRCODE_INVALUSE;
	if (function == NULL) return TENUIS_ERRCODE_INVALUSE;

	vm->interrupts[interrupt] = function;
	return TENUIS_ERRCODE_NOERR;
}

int tenuis_intdel (tenuis *vm, int interrupt) {
	if (vm == NULL) return TENUIS_ERRCODE_INVALUSE;
	vm->interrupts[interrupt] = NULL;
	return TENUIS_ERRCODE_NOERR;
}

int tenuis_vfsadd (tenuis *vm, const char *base, tenuis_vfsresolver function) {
	if (vm == NULL) return TENUIS_ERRCODE_INVALUSE;
	if (base == NULL) return TENUIS_ERRCODE_INVALUSE;
	if (vm->vfs == NULL) return TENUIS_ERRCODE_INVALUSE;
	if (vm->vfs->fsmap == NULL) return TENUIS_ERRCODE_INVALUSE;

	for (int i = 0; vm->vfs->fsmap[i + 1] != NULL; i++) {
		vm->vfs->fsmap[i].prefix = base;
		vm->vfs->fsmap[i].resolver = function;

		vm->vfs->fsmap[i + 1].prefix = NULL;
		vm->vfs->fsmap[i + 1].resolver = NULL;
	}

	return TENUIS_ERRCODE_NOERR;
}

int tenuis_vfsrestrict (tenuis *vm, const char *base) {
	if (vm == NULL) return TENUIS_ERRCODE_INVALUSE;
	if (base == NULL) return TENUIS_ERRCODE_INVALUSE;
	if (vm->vfs == NULL) return TENUIS_ERRCODE_INVALUSE;
	if (vm->vfs->fsinval == NULL) return TENUIS_ERRCODE_INVALUSE;

	for (int i = 0; vm->vfs->fsinval[i + 1] != NULL; i++) {
		vm->vfs->fsinval[i] = base;
		vm->vfs->fsinval[i + 1] = NULL;
	}

	return TENUIS_ERRCODE_NOERR;
}

/* easy-init helpers */

int tenuis_intadd_default (tenuis *vm) {
	if (vm == NULL) return TENUIS_ERRCODE_INVALUSE;
	intinit(vm);
	return TENUIS_ERRCODE_NOERR;
}
