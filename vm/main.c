#include <stdio.h>
#include <stdlib.h>
#include <setjmp.h>
#include "vm.h"
#include "vfs.h"
#include "int.h"

static void _Noreturn usage (const char *name) {
	printf("%s: %s %s\n", name, name, "[program]");
	exit(1);
}

int main(int argc, char **argv) {
	struct vm vm = {0};

	if (argc != 2) usage(argv[0]);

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

	/* the exit path must exist before anything can call error() */
	int jret = setjmp(vm.exit);
	if (jret == 0) {
		proginit(&vm, program, programsize);
		free(program);
		intinit(&vm);
		vfsinit(&vm);
		interpret(&vm);
	} else {

		/* cleanup */
		free(vm.heap);
		for (int p = 0; p < VMNPERMS; p++) free(vm.perms[p]);
		for (int p = 0; p < 3; p++) free(vm.uperms[p]);
	}

	return vm.errcode;
}
