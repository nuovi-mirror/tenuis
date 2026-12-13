#include <stdio.h>
#include <stdlib.h>
#include <setjmp.h>
#include "vm.h"
#include "vfs.h"
#include "int.h"

int main(int argc, char **argv) {
	struct vm vm = {0};

	proginit(&vm, argc, argv);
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
