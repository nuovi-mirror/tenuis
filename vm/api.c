#include <stdlib.h>
#include <string.h>
#include "vm.h"
#include "int.h"
#include "vfs.h"
#include "tenuis.h"
#include "results.h"

tenuis *tenuis_new (void) {
	return calloc(1, sizeof(tenuis));
}

/* for a VM that was never initialized, or already destroyed */
void tenuis_free (tenuis *vm) {
	free(vm);
}

int tenuis_init (tenuis *vm, const char *program, unsigned long long programsize) {
	if (vm == NULL) return TENUIS_ERRCODE_INVALUSE;
	if (program == NULL) return TENUIS_ERRCODE_INVALUSE;
	if (programsize == 0) return TENUIS_ERRCODE_INVALUSE;

	memset(vm, 0, sizeof(tenuis));

	int jret = setjmp(vm->exit);
	if (jret == 0) proginit(vm, program, programsize);
	else return TENUIS_ERRCODE_INTERNAL;
	vm->results = results_new();
	if (vm->results == NULL) return TENUIS_ERRCODE_INTERNAL;
	return TENUIS_ERRCODE_NOERR;
}

int tenuis_start (tenuis *vm) {
	if (vm == NULL) return TENUIS_ERRCODE_INVALUSE;
	if (vm->heap == NULL) return TENUIS_ERRCODE_INVALUSE;
	if (vm->interrupts == NULL || vm->intdeny == NULL) return TENUIS_ERRCODE_INVALUSE;
	if (vm->results != NULL) results_clear(vm->results);
	int jret = setjmp(vm->exit);
	if (jret == 0) interpret(vm);
	return vm->errcode;
}

int tenuis_setargs (tenuis *vm, int argc, const char *const *argv) {
	if (vm == NULL || argc < 0 || (argc > 0 && argv == NULL))
		return TENUIS_ERRCODE_INVALUSE;
	vm->nargs = argc;
	vm->args = argv;
	return TENUIS_ERRCODE_NOERR;
}

int tenuis_destroy (tenuis *vm) {
	if (vm == NULL) return TENUIS_ERRCODE_INVALUSE;
	results_free(vm->results);
	vm->results = NULL;
	vfsfree(vm->vfs);
	vm->vfs = NULL;
	free(vm->heap);
	mm_free(vm);
	free(vm->interrupts);
	free(vm->intdeny);
	inflatefree(vm);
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

int tenuis_vfsinit (tenuis *vm) {
	if (vm == NULL) return TENUIS_ERRCODE_INVALUSE;

	if (vfsinit(vm) != 0) return TENUIS_ERRCODE_INTERNAL;
	return TENUIS_ERRCODE_NOERR;
}

int tenuis_vfsadd (tenuis *vm, const char *base, tenuis_vfsresolver function) {
	if (vm == NULL) return TENUIS_ERRCODE_INVALUSE;
	if (base == NULL) return TENUIS_ERRCODE_INVALUSE;
	if (function == NULL) return TENUIS_ERRCODE_INVALUSE;
	if (vm->vfs == NULL) return TENUIS_ERRCODE_INVALUSE;

	if (base[0] != '%' || base[1] == '\0' || strchr(base, '/') != NULL)
		return TENUIS_ERRCODE_INVALUSE;

	if (vfsaddbase(vm->vfs, base, function) != 0) return TENUIS_ERRCODE_INTERNAL;
	return TENUIS_ERRCODE_NOERR;
}

int tenuis_vfsrestrict (tenuis *vm, const char *base) {
	if (vm == NULL) return TENUIS_ERRCODE_INVALUSE;
	if (base == NULL || base[0] == '\0') return TENUIS_ERRCODE_INVALUSE;
	if (vm->vfs == NULL) return TENUIS_ERRCODE_INVALUSE;

	if (vfsaddrestrict(vm->vfs, base) != 0) return TENUIS_ERRCODE_INTERNAL;
	return TENUIS_ERRCODE_NOERR;
}

/* easy-init helpers */
int tenuis_intadd_default (tenuis *vm) {
	if (vm == NULL) return TENUIS_ERRCODE_INVALUSE;
	intinit(vm);
	return TENUIS_ERRCODE_NOERR;
}

int tenuis_vfsadd_default (tenuis *vm) {
	if (vm == NULL) return TENUIS_ERRCODE_INVALUSE;
	if (vm->vfs == NULL) return TENUIS_ERRCODE_INVALUSE;

	if (vfsdefbases(vm->vfs) != 0) return TENUIS_ERRCODE_INTERNAL;
	return TENUIS_ERRCODE_NOERR;
}

int tenuis_vfsrestrict_default (tenuis *vm) {
	if (vm == NULL) return TENUIS_ERRCODE_INVALUSE;
	if (vm->vfs == NULL) return TENUIS_ERRCODE_INVALUSE;

	if (vfsdefrestrict(vm->vfs) != 0) return TENUIS_ERRCODE_INTERNAL;
	return TENUIS_ERRCODE_NOERR;
}
