#include <stdio.h>
#include <stdlib.h>
#include "vm.h"
#include "vfs.h"
#include "int.h"

int main(int argc, char **argv) {
	struct vm vm = {0};

	proginit(&vm, argc, argv);
	intinit(&vm);
	vfsinit(&vm);

	interpret(&vm);

	/* Cleanup */
	free(vm.heap);
	return 0;
}
