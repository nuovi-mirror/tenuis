#include <stdio.h>
#include <stdlib.h>
#include <setjmp.h>
#include <stdint.h>
#include "tenuis.h"

static void _Noreturn usage (const char *name) {
	printf("%s: %s %s\n", name, name, "program [args...]");
	exit(1);
}

int main(int argc, char **argv) {
	tenuis *vm = tenuis_new();
	if (vm == NULL) return 1;

	if (argc < 2) usage(argv[0]);

	FILE *f = fopen(argv[1], "rb");
	if (f == NULL) usage(argv[0]);

	fseek(f, 0, SEEK_END);
	unsigned long long programsize = ftell(f);

	char *program = (char *)malloc(programsize);
	if (program == NULL) {
		perror("malloc");
		exit(1);
	}

	rewind(f);
	if (fread(program, 1, programsize, f) != programsize) {
		perror("fread");
		exit(1);
	}
	fclose(f);

	if (tenuis_init(vm, program, programsize) != TENUIS_ERRCODE_NOERR) {
		fprintf(stderr, "%s: failed to load %s\n", argv[0], argv[1]);
		return 1;
	}
	tenuis_intadd_default(vm);
	/* argv[0] of the program is its own path */
	tenuis_setargs(vm, argc - 1, (const char *const *)(argv + 1));
	tenuis_vfsinit(vm);
	tenuis_vfsadd_default(vm);
	tenuis_vfsrestrict_default(vm);
	int ret = tenuis_start(vm);

	/* exit status: the first word of the first result, unless the VM failed */
	if (ret == 0) {
		size_t len;
		const unsigned char *p = tenuis_results_get(tenuis_getresults(vm), 0, &len);
		if (p != NULL && len < 4) ret = 1;
		else if (p != NULL)
			ret = (int)((uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]);
	}
	tenuis_destroy(vm);
	tenuis_free(vm);

	return ret;
}
