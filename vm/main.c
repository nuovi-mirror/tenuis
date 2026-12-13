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

	if (argc > 2) usage(argv[0]);

	FILE *f = fopen(argv[1], "r");
	if (f == NULL) usage(argv[0]);

	fseek(f, 0, SEEK_END);
	unsigned long long programsize = ftell(f);

	char *program = (char *)malloc(programsize);
	if (program == NULL) {
		perror("malloc");
		exit(1);
	}

	proginit(&vm, program, programsize);
	intinit(&vm);
	vfsinit(&vm);

	int jret = setjmp(vm.exit);
	if (jret == 0) interpret(&vm);
	else {

		/* cleanup */
		free(vm.heap);
		for (int p = 0; p < VMNPERMS; p++) free(vm.perms[p]);
		for (int p = 0; p < 3; p++) free(vm.uperms[p]);
	}

/*	puts("Got back to main"); */
	return vm.errcode;
}
