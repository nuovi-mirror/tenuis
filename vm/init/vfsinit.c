#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "vm.h"
#include "vfs.h"

#define VFS_MAX_OPEN 24 /* XXX testing value */

void vfsfree (struct vfs *vfs) {
	if (vfs == NULL) return;

	/* a destroyed vm must not leak the host descriptors it still has open */
	if (vfs->open != NULL)
		for (unsigned int i = 0; i < vfs->maxopen; i++)
			if (vfs->open[i] != NULL) vfsclose(vfs, vfs->open[i]);

	/* the tables own copies of every string in them */
	if (vfs->fsmap != NULL)
		for (size_t i = 0; vfs->fsmap[i].prefix != NULL; i++)
			free((void *)vfs->fsmap[i].prefix);
	if (vfs->fsinval != NULL)
		for (size_t i = 0; vfs->fsinval[i] != NULL; i++)
			free((void *)vfs->fsinval[i]);

	pthread_mutex_destroy(&vfs->lock);
	free(vfs->open);
	free((void *)vfs->fsinval);
	free(vfs->fsmap);
	free(vfs->cwd);
	free(vfs);
}

/* creates an empty vfs: no bases and nothing restricted, so every open
 * fails until bases are added with vfsaddbase() or vfsdefbases() */
int vfsinit (struct vm *vm) {
	if (vm->vfs != NULL) return 0;	/* already set up */

	struct vfs *vfs = calloc(1, sizeof(struct vfs));
	if (vfs == NULL) goto err;
	if (pthread_mutex_init(&vfs->lock, NULL) != 0) { free(vfs); vfs = NULL; goto err; }

	/* both tables are terminated arrays that grow as entries are added */
	vfs->fsmap = calloc(1, sizeof(struct fsmapper));
	vfs->fsinval = calloc(1, sizeof(const char *));
	vfs->open = calloc(VFS_MAX_OPEN, sizeof(struct file *));
	if (vfs->fsmap == NULL || vfs->fsinval == NULL || vfs->open == NULL)
		goto err;

	vfs->maxopen = VFS_MAX_OPEN;
	vfs->curropen = 0;

	/* base for %curr; if this fails %curr simply never resolves */
	vfs->cwd = getcwd(NULL, 0);

	vm->vfs = vfs;
	return 0;

err:
	vfsfree(vfs);
	vm->vfs = NULL;
	return -1;
}

/* map a prefix such as "%data" to a resolver. an existing prefix has its
 * resolver replaced, so a default base can be overridden */
int vfsaddbase (struct vfs *vfs, const char *prefix, vfs_resolver resolver) {
	if (vfs == NULL || prefix == NULL || resolver == NULL) return -1;

	int ret = -1;
	pthread_mutex_lock(&vfs->lock);

	size_t n = 0;
	for (; vfs->fsmap[n].prefix != NULL; n++) {
		if (strcmp(vfs->fsmap[n].prefix, prefix) == 0) {
			vfs->fsmap[n].resolver = resolver;
			ret = 0;
			goto out;
		}
	}

	char *copy = strdup(prefix);
	if (copy == NULL) goto out;

	struct fsmapper *grown = realloc(vfs->fsmap, (n + 2) * sizeof(*grown));
	if (grown == NULL) { free(copy); goto out; }

	vfs->fsmap = grown;
	grown[n].prefix = copy;
	grown[n].resolver = resolver;
	grown[n + 1].prefix = NULL;	/* terminator */
	grown[n + 1].resolver = NULL;
	ret = 0;

out:
	pthread_mutex_unlock(&vfs->lock);
	return ret;
}

/* add a host path to the no-open list; adding one twice is a no-op */
int vfsaddrestrict (struct vfs *vfs, const char *path) {
	if (vfs == NULL || path == NULL || path[0] == '\0') return -1;

	int ret = -1;
	pthread_mutex_lock(&vfs->lock);

	size_t n = 0;
	for (; vfs->fsinval[n] != NULL; n++) {
		if (strcmp(vfs->fsinval[n], path) == 0) {
			ret = 0;
			goto out;
		}
	}

	char *copy = strdup(path);
	if (copy == NULL) goto out;

	const char **grown = realloc((void *)vfs->fsinval, (n + 2) * sizeof(*grown));
	if (grown == NULL) { free(copy); goto out; }

	vfs->fsinval = grown;
	grown[n] = copy;
	grown[n + 1] = NULL;	/* terminator */
	ret = 0;

out:
	pthread_mutex_unlock(&vfs->lock);
	return ret;
}

/* %home, %temp, %curr and %real */
int vfsdefbases (struct vfs *vfs) {
	static const struct fsmapper map[] = {
		{ "%home", resolver_home },
		{ "%temp", resolver_temp },
		{ "%curr", resolver_curr },
		{ "%real", resolver_real },
		{ NULL, NULL }		/* terminator */
	};

	for (size_t i = 0; map[i].prefix != NULL; i++)
		if (vfsaddbase(vfs, map[i].prefix, map[i].resolver) != 0) return -1;
	return 0;
}

/* host paths that can never be opened, whatever base they are reached by */
int vfsdefrestrict (struct vfs *vfs) {
	static const char *const nopen[] = {
		"/dev/",
		"/proc/",
		"/etc/",
		"/root/",
		"/run/",
		"/var/run/",
		NULL			/* terminator */
	};

	for (size_t i = 0; nopen[i] != NULL; i++)
		if (vfsaddrestrict(vfs, nopen[i]) != 0) return -1;
	return 0;
}
