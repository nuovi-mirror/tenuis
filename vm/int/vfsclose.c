#include "vm.h"
#include "vfs.h"
#include "../locks.c"

void int_vfsclose (struct vm *vm) {
	word vfd = rload(vm, 0);
	unsigned int status = 0;

	if (vm->vfs == NULL) {
		rstore(vm, 0, VFSERRINTERNAL);
		return;
	}

	pthread_mutex_lock(&vm->vfs->lock);
	struct file *file = vfsvfdmap(vm->vfs, vfd);
	if (file == NULL) status = VFSERRUSAGE;
	else if (vfsclose(vm->vfs, file) != 0) status = VFSERRGENERIC;
	pthread_mutex_unlock(&vm->vfs->lock);

	rstore(vm, 0, status);
}
