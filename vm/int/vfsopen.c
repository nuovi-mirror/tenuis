#include "vm.h"
#include "vfs.h"
#include "../locks.c"

void int_vfsopen (struct vm *vm) {
	word baddrfname = rload(vm, 0);
	word baddrfnamelen = rload(vm, 1);
	word flagsmap = rload(vm, 2);

	rlockmem(vm);
	checkrange(vm, baddrfname / 4, baddrfnamelen / 4);
	/* we woulda faulted if the address was not safe to read
	 * so we can continue now */

	char temp[baddrfnamelen + 1];
	char tptr = &temp[0];
 
	for (word i = 0; i < baddrfnamelen; i++)
		temp[i] = breads(vm, baddrfname + i);

	temp[baddrfnamelen + 1] = '\0';

	struct fsflags flags;
	vfsmaptoflags(vm->vfs, &flags, flagsmap);
	struct file *file = vfsopen(tptr, vm->vfs, &flags);
	if (file == NULL) goto err;

	rstore(vm, 0, 0);		/* C boolean true */
	rstore(vm, 1, file->vfd);	/* the virtual file descriptor */
	return;

err:
	rstore(vm, 0, 1);	/* C boolean false */
	rstore(vm, 1, 0);	/* 0 file size */
	return;
}
