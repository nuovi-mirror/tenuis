#include <stdlib.h>
#include <string.h>
#include "vm.h"
#include "int.h"
#include "vfs.h"
#include "tenuis.h"
#include "results.h"
#include "inflate.h"

/* largest program a gzip file may expand to */
#define VMMAXIMAGEBYTES (256u << 20)

static uint32_t be32 (const uint8_t *p) {
	return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

static char *unpack (const char *program, unsigned long long size, unsigned long long *outsize) {
	uint8_t header[VMHEADERWORDS * 4];
	struct zstream *s = zstream_new(F_GZIP);
	if (s == NULL) return NULL;

	struct zbuf io = { (const uint8_t *)program, size, header, sizeof header };
	uint8_t *image = NULL;

	if (zstream_run(s, &io) < 0 || io.outlen != 0 || be32(header) != VMMAGIC) goto bad;

	uint64_t bytes = ((uint64_t)VMHEADERWORDS + be32(header + 16) + be32(header + 20)) * 4;
	if (bytes > VMMAXIMAGEBYTES) goto bad;

	image = malloc(bytes);
	if (image == NULL) goto bad;
	memcpy(image, header, sizeof header);

	io.out = image + sizeof header;
	io.outlen = bytes - sizeof header;
	/* the stream must end here, with the image full and no input left over */
	if (zstream_run(s, &io) != Z_END || io.outlen != 0 || io.inlen != 0) goto bad;

	zstream_free(s);
	*outsize = bytes;
	return (char *)image;

bad:
	zstream_free(s);
	free(image);
	return NULL;
}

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

	char *image = NULL;
	if (programsize >= 2 && (unsigned char)program[0] == 0x1f && (unsigned char)program[1] == 0x8b) {
		image = unpack(program, programsize, &programsize);
		if (image == NULL) return TENUIS_ERRCODE_INVALUSE;
		program = image;
	}

	int jret = setjmp(vm->exit);
	if (jret == 0) proginit(vm, program, programsize);
	free(image);	/* proginit copies what it needs */
	if (jret != 0) return TENUIS_ERRCODE_INTERNAL;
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
