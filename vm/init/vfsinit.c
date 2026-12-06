#include <stdlib.h>
#include "vm.h"
#include "vfs.h"

#define VFS_NOPEN_ENTRIES 7
#define VFS_MAP_ENTRIES 4

void vfsinit (struct vm *vm) {
	/* initialize the vfs */
	struct vfs *vfs = calloc(1, sizeof(struct vfs));
	struct fsmapper *vfsmap = calloc(VFS_MAP_ENTRIES, sizeof(struct fsmapper));
	const char **vfsnopen = calloc(VFS_NOPEN_ENTRIES, sizeof(const char *));

	vfsmap[0] = (struct fsmapper){ "%home", resolver_home };
	vfsmap[1] = (struct fsmapper){ "%temp", resolver_temp };
	vfsmap[2] = (struct fsmapper){ "%real", resolver_real };
	vfsmap[3] = (struct fsmapper){ NULL, NULL };

	vfsnopen[0] = "/dev/";
	vfsnopen[1] = "/proc/";
	vfsnopen[2] = "/etc/";
	vfsnopen[3] = "/root/";
	vfsnopen[4] = "/run/";
	vfsnopen[5] = "/var/run/";
	vfsnopen[6] = NULL;

	vfs->fsmap = vfsmap;
	vfs->fsinval = vfsnopen;
	vfs->maxopen = 24; /* XXX testing value */
	vfs->curropen = 0;

	for (word i = 0; i < VFS_MAP_ENTRIES; i++)
		vfs->open[i] = NULL;

	vm->vfs = vfs;
}
