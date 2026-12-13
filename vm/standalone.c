#include <stdio.h>
#include <stdlib.h>
#include <setjmp.h>
#include "vm.h"
#include "vfs.h"
#include "int.h"
#include "tenuis.h"

static void _Noreturn usage (const char *name) {
	printf("%s: %s %s\n", name, name, "[program]");
	exit(1);
}

int main(int argc, char **argv) {
	tenuis vm = {0};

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

	tenuis_init(&vm, program, programsize);
	tenuis_intadd_default(&vm);
	tenuis_vfsinit(&vm);
	tenuis_vfsadd_default(&vm);
	tenuis_vfsrestrict_default(&vm);
	int ret = tenuis_start(&vm);
	tenuis_destroy(&vm);

	return ret;
}
