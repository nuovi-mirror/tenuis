#include <string.h>
#include "vm.h"
#include "vfs.h"
#include "../locks.c"

#define VFSNAMEMAX 4096		/* longest VFS path, in bytes */

void int_vfsopen (struct vm *vm) {
	word baddr = rload(vm, 0);
	word len = rload(vm, 1);
	word flagsmap = rload(vm, 2);

	char name[VFSNAMEMAX + 1];
	struct fsflags flags;
	unsigned int status = 0;
	word vfd = 0;

	/* an anonymous file has no path, so there is none to read */
	int anon = (flagsmap & 0x100u) != 0;

	if (vm->vfs == NULL) { status = VFSERRINTERNAL; goto done; }
	if (!anon && (len == 0 || len > VFSNAMEMAX)) { status = VFSERRINVALPATH; goto done; }
	/* read, write, dir, creat, enter, del and anon; stat and err aren't
	 * wired up yet */
	if (flagsmap & ~0x13Fu) { status = VFSERRFLAGS; goto done; }

	if (anon) {
		name[0] = '\0';
	} else {
		checkbrange(vm, baddr, len, VMPERM_R);

		rlockmem(vm);
		for (word i = 0; i < len; i++)
			name[i] = (char)breads(vm, baddr + i);
		frlockmem(vm);
		name[len] = '\0';

		if (memchr(name, '\0', len) != NULL) {	/* embedded NUL */
			status = VFSERRINVALPATH;
			goto done;
		}
	}

	vfsmaptoflags(vm->vfs, &flags, flagsmap);

	pthread_mutex_lock(&vm->vfs->lock);
	struct file *file = vfsopen(name, vm->vfs, &flags);
	if (file != NULL) vfd = file->vfd;
	else status = vm->vfs->err ? vm->vfs->err : VFSERRGENERIC;
	pthread_mutex_unlock(&vm->vfs->lock);

done:
	rstore(vm, 1, vfd);
	rstore(vm, 0, status);
}
