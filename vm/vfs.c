#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdbool.h>
#include <sys/types.h>
#include <sys/stat.h>
#include "vm.h"
#include "vfs.h"

#ifndef O_CLOEXEC
#define O_CLOEXEC 0
#endif

#include "vm.h"

const char *resolver_home (struct vfs *vfs, struct file *file) {
	return getenv("HOME");
}

const char *resolver_temp (struct vfs *vfs, struct file *file) {
	return "/tmp/";
}

const char *resolver_curr (struct vfs *vfs, struct file *file) {
	return (const char *)vfs->cwd;
}

const char *resolver_real (struct vfs *vfs, struct file *file) {
	return "/";
}

/* UNIX implimentation */

/* is the canonical path real inside the canonical directory base? */
static int pathwithin (const char *real, const char *base) {
	size_t n = strlen(base);

	if (n == 1 && base[0] == '/') return real[0] == '/';
	return strncmp(real, base, n) == 0 && real[n] == '/';
}

/* is the canonical path real equal to, or inside, the blocklist entry? */
static int pathblocked (const char *real, const char *entry) {
	size_t n = strlen(entry);

	while (n > 1 && entry[n - 1] == '/') n--;
	if (n == 1 && entry[0] == '/') return 1;
	return strncmp(real, entry, n) == 0 && (real[n] == '/' || real[n] == '\0');
}

struct file *vfsopen (const char *path, struct vfs *vfs, struct fsflags *flags) {
	struct file *file = NULL;
	char *scpy = NULL, *rpath = NULL, *rbase = NULL, *real = NULL;
	char *vmpath = NULL;
	const char *base, *remaining;
	unsigned int err = VFSERRGENERIC;
	unsigned int i, slot;
	int uflags, fd = -1;
	struct stat st;
	char *p;

	if (vfs == NULL) return NULL;
	if (path == NULL || flags == NULL) { err = VFSERRUSAGE; goto fail; }
	if (path[0] != '%') { err = VFSERRINVALPATH; goto fail; }
	if (vfs->curropen >= vfs->maxopen) { err = VFSERRCLOSE; goto fail; }

	if (flags->read && flags->write) uflags = O_RDWR;
	else if (flags->read) uflags = O_RDONLY;
	else if (flags->write) uflags = O_WRONLY;
	else { err = VFSERRFLAGS; goto fail; }

	scpy = strdup(path);
	if (scpy == NULL) { err = VFSERRINTERNAL; goto fail; }

	p = strchr(scpy, '/');
	if (p == NULL) { err = VFSERRINVALPATH; goto fail; }
	*p = '\0';
	remaining = p + 1;

	for (i = 0; vfs->fsmap[i].prefix != NULL; i++)
		if (strcmp(vfs->fsmap[i].prefix, scpy) == 0) break;
	if (vfs->fsmap[i].prefix == NULL) { err = VFSERRINVALPATH; goto fail; }

	base = vfs->fsmap[i].resolver(vfs, NULL);
	if (base == NULL) { err = VFSERRINVALPATH; goto fail; }

	size_t len = strlen(base) + strlen(remaining) + 2;
	rpath = malloc(len);
	if (rpath == NULL) { err = VFSERRINTERNAL; goto fail; }
	snprintf(rpath, len, "%s/%s", base, remaining);

	rbase = realpath(base, NULL);
	if (rbase == NULL) { err = VFSERRINVALPATH; goto fail; }
	real = realpath(rpath, NULL);
	if (real == NULL) { err = VFSERRINVALPATH; goto fail; }

	/* must stay inside the directory its prefix maps to */
	if (!pathwithin(real, rbase)) { err = VFSERRRESTRICTED; goto fail; }

	for (i = 0; vfs->fsinval[i] != NULL; i++)
		if (pathblocked(real, vfs->fsinval[i])) {
			err = VFSERRRESTRICTED;
			goto fail;
		}

	fd = open(real, uflags | O_NONBLOCK | O_CLOEXEC);
	if (fd == -1) { err = VFSERRINVALPATH; goto fail; }

	if (fstat(fd, &st) != 0) { err = VFSERRINTERNAL; goto fail; }
	if (!S_ISREG(st.st_mode)) { err = VFSERRRESTRICTED; goto fail; }

	/* allocate a vfd: the first free slot */
	for (slot = 0; slot < vfs->maxopen; slot++)
		if (vfs->open[slot] == NULL) break;
	if (slot == vfs->maxopen) { err = VFSERRCLOSE; goto fail; }

	file = calloc(1, sizeof(struct file));
	vmpath = strdup(path);
	if (file == NULL || vmpath == NULL) { err = VFSERRINTERNAL; goto fail; }

	file->fd = fd;
	file->vfd = slot;
	file->size = (unsigned long)st.st_size;
	file->err = 0;
	file->flags = *flags;
	file->realpath = real;		/* the file owns these now */
	file->vmpath = vmpath;

	vfs->open[slot] = file;
	vfs->curropen++;

	free(scpy);
	free(rpath);
	free(rbase);
	return file;

fail:
	if (fd != -1) close(fd);
	free(scpy);
	free(rpath);
	free(rbase);
	free(real);
	free(vmpath);
	free(file);
	vfs->err = err;
	return NULL;
}

int vfsclose (struct vfs *vfs, struct file *file) {
	if (vfs == NULL || file == NULL) return -1;
	if (file->vfd >= vfs->maxopen || vfs->open[file->vfd] != file) return -1;

	vfs->open[file->vfd] = NULL;
	vfs->curropen--;

	int ret = close(file->fd);
	free((void *)file->realpath);
	free((void *)file->vmpath);
	free(file);

	return ret == 0 ? 0 : -1;
}

/* returns the size of the file on the host, or -1 on error */
long vfsgetrsize (struct file *file) {
	if (file == NULL) return -1;

	struct stat st;
	if (fstat(file->fd, &st) != 0) return -1;
	return (long)st.st_size;
}

void vfsupdate (struct file *file) {
	if (file == NULL) return;

	long size = vfsgetrsize(file);
	if (size >= 0) file->size = (unsigned long)size;
}

struct file *vfsvfdmap (struct vfs *vfs, word vfd) {
	if (vfs == NULL) return NULL;
	if (vfd >= vfs->maxopen) return NULL;
	return vfs->open[vfd];
}

/* returns bytes read (may be short), or -1 on error with file->err set */
int vfsread (struct file *file, void *buff, dword size, dword offset) {
	if (file == NULL) return -1;
	if (!file->flags.read || file->flags.dir) return -1;

	if (!file->flags.read) { file->err = VFSERRFLAGS; return -1; }
	if (size > INT_MAX) size = INT_MAX;	/* keep the result in an int */
	if (offset > (dword)INT64_MAX) { file->err = VFSERRUSAGE; return -1; }

	ssize_t ret = pread(file->fd, buff, (size_t)size, (off_t)offset);
	if (ret == -1) { file->err = VFSERRGENERIC; return -1; }

	file->err = 0;
	return (int)ret;
}

/* returns bytes written (may be short), or -1 on error with file->err set */
int vfswrite (struct file *file, void *buff, dword size, dword offset) {
	if (file == NULL || buff == NULL) return -1;
	if (!file->flags.write || file->flags.dir) return -1;
	if (size == 0) return 0;

	if (!file->flags.write) { file->err = VFSERRFLAGS; return -1; }
	if (size > INT_MAX) size = INT_MAX;
	if (offset > (dword)INT64_MAX) { file->err = VFSERRUSAGE; return -1; }

	ssize_t ret = pwrite(file->fd, buff, (size_t)size, (off_t)offset);
	if (ret == -1) { file->err = VFSERRGENERIC; return -1; }

	file->err = 0;
	if (offset + (dword)ret > file->size)	/* keep size current, no syscall */
		file->size = (unsigned long)(offset + (dword)ret);
	return (int)ret;
}

int vfsdirenter (struct vfs *vfs, struct file *file) {
	if (vfs == NULL || file == NULL) return -1;
	if (!file->flags.dir || !file->flags.enter) return -1;

	char *cwd = strdup(file->realpath);	/* the file frees its own on close */
	if (cwd == NULL) return -1;

	free(vfs->cwd);
	vfs->cwd = cwd;
	return 0;
}

void vfsmaptoflags (struct vfs *vfs, struct fsflags *flags, word flagsmap) {
	(void)vfs;

	flags->read = checkbit(flagsmap, 31) ? 1 : 0;
	flags->write = checkbit(flagsmap, 30) ? 1 : 0;
	flags->dir = checkbit(flagsmap, 29) ? 1 : 0;
	flags->creat = checkbit(flagsmap, 28) ? 1 : 0;
	flags->enter = checkbit(flagsmap, 27) ? 1 : 0;
	flags->del = checkbit(flagsmap, 26) ? 1 : 0;
	flags->stat = checkbit(flagsmap, 25) ? 1 : 0;
	flags->err = checkbit(flagsmap, 24) ? 1 : 0;
}

word vfsflagstomap (struct vfs *vfs, struct fsflags *flags) {
	word map = 0;
	(void)vfs;

	if (flags->read) setbit(&map, 31);
	if (flags->write) setbit(&map, 30);
	if (flags->dir) setbit(&map, 29);
	if (flags->creat) setbit(&map, 28);
	if (flags->enter) setbit(&map, 27);
	if (flags->del) setbit(&map, 26);
	if (flags->stat) setbit(&map, 25);
	if (flags->err) setbit(&map, 24);

	return map;
}
