#include <stdlib.h>
#include "vm.h"
#include "vfs.h"

#define VFS_MAX_OPEN 24 /* XXX testing value */

static void vfsfree (struct vfs *vfs) {
	if (vfs == NULL) return;
	pthread_mutex_destroy(&vfs->lock);
	free(vfs->open);
	free((void *)vfs->fsinval);
	free(vfs->fsmap);
	free(vfs);
}

void vfsinit (struct vm *vm) {
	static const struct fsmapper map[] = {
		{ "%home", resolver_home },
		{ "%temp", resolver_temp },
		{ "%curr", resolver_curr },
		{ "%real", resolver_real },
		{ NULL, NULL }		/* terminator */
	};

	static const char *const nopen[] = {
		"/dev/",
		"/proc/",
		"/etc/",
		"/root/",
		"/run/",
		"/var/run/",
		NULL			/* terminator */
	};

	/* initialize the vfs */
	struct vfs *vfs = calloc(1, sizeof(struct vfs));
	if (vfs == NULL) goto err;
	if (pthread_mutex_init(&vfs->lock, NULL) != 0) { free(vfs); vfs = NULL; goto err; }

	/* the tables are copied to the heap so struct vfs owns all
	 * of its memory and vfsfree() can release it uniformly */
	vfs->fsmap = malloc(sizeof(map));
	vfs->fsinval = malloc(sizeof(nopen));
	vfs->open = calloc(VFS_MAX_OPEN, sizeof(struct file *));
	if (vfs->fsmap == NULL || vfs->fsinval == NULL || vfs->open == NULL)
		goto err;

	for (size_t i = 0; i < sizeof(map) / sizeof(map[0]); i++)
		vfs->fsmap[i] = map[i];

	for (size_t i = 0; i < sizeof(nopen) / sizeof(nopen[0]); i++)
		vfs->fsinval[i] = nopen[i];

	vfs->maxopen = VFS_MAX_OPEN;
	vfs->curropen = 0;

	vm->vfs = vfs;
	return;

err:
	vfsfree(vfs);
	vm->vfs = NULL;
}
