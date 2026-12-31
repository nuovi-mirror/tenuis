#include "vm.h"
#include "vfs.h"
#include "../locks.c"

#define VFSCHUNK 4096		/* bytes moved through the host stack at once */

void int_vfsread (struct vm *vm) {
	word vfd = rload(vm, 0);
	word baddr = rload(vm, 1);
	dword size = ((dword)rload(vm, 2) << 32) | rload(vm, 3);
	dword offset = ((dword)rload(vm, 4) << 32) | rload(vm, 5);

	byte chunk[VFSCHUNK];
	unsigned int status = 0;
	dword done = 0;

	if (vm->vfs == NULL) { status = VFSERRINTERNAL; goto out; }

	checkbrange(vm, baddr, size, VMPERM_W);

	pthread_mutex_lock(&vm->vfs->lock);
	struct file *file = vfsvfdmap(vm->vfs, vfd);
	if (file == NULL) status = VFSERRUSAGE;

	while (file != NULL && done < size) {
		dword want = size - done;
		if (want > VFSCHUNK) want = VFSCHUNK;

		int ret = vfsread(file, chunk, want, offset + done);
		if (ret < 0) {
			if (done == 0)
				status = file->err ? file->err : VFSERRGENERIC;
			break;
		}
		if (ret == 0) break;	/* end of file */

		wlockmem(vm);
		for (int i = 0; i < ret; i++)
			bwrites(vm, baddr + (word)done + (word)i, chunk[i]);
		fwlockmem(vm);

		done += (dword)ret;
		if ((dword)ret < want) break;	/* short read */
	}
	pthread_mutex_unlock(&vm->vfs->lock);

out:
	rstore(vm, 1, (word)done);
	rstore(vm, 0, status);
}
