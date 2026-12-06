#include "vm.h"
#include "vfs.h"
#include "../locks.c"

void int_vfsread (struct vm *vm) {
	word vfd = rload(vm, 0);
	word bbuffptr = rload(vm, 1);
	word sizeh = rload(vm, 2);
	word sizel = rload(vm, 3);
	word offseth = rload(vm, 4);
	word offsetl = rload(vm, 5);

	dword size = ((dword)sizeh << 32) | sizel;
	dword offset = ((dword)offseth << 32) | offsetl;

	byte temp[size];
	byte *tptr = &temp[0];

	struct file *file = vfsvfdmap(vm->vfs, vfd);
	if (file == NULL) goto err;

	checkrange(vm, bbuffptr / 4, size / 4);
	/* we woulda faulted if the address was invalid
	 * so we can just write the data now */

	int ret = vfsread(file, tptr, size, offset);
	if (ret == -1) goto err;

	for (word i = 0; i < size; i++)
		bwrites(vm, bbuffptr + i, tptr[i]);

	rstore(vm, 0, 0);	/* C boolean true */
	rstore(vm, 1, ret);	/* bytes read */
	return;

err:
	rstore(vm, 0, 0);	/* C boolean false */
	rstore(vm, 1, 0);	/* 0 bytes read */
	return;	
}
