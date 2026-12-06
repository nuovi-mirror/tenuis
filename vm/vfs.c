#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include "vm.h"
#include "vfs.h"

const char *resolver_home (void) {
	return getenv("HOME");
}

const char *resolver_temp (void) {
	return "/tmp/";
}

const char *resolver_real (void) {
	return "/";
}

/* UNIX implimentation */

struct file *vfsopen (const char *path, struct vfs *vfs, struct fsflags *flags) {
	struct file *file = (struct file *)malloc(sizeof(struct file));
	if (file == NULL) return NULL; /* XXX add better handling here */
	if (path == NULL) { file->err = VFSERRUSAGE; return file; }
	if (path[0] != '%') { file->err = VFSERRINVALPATH; return file; }
	if (vfs == NULL) { file->err = VFSERRUSAGE; return file; }
	if (flags == NULL) { file->err = VFSERRUSAGE; return file; }

	char *scpy = strdup(path);
	if (scpy == NULL) { file->err = VFSERRINTERNAL; return file; } 

	char *p = strchr(scpy, '/');
	if (p == NULL) { 
		free(scpy);
		file->err = VFSERRINVALPATH;
		return file;
	}

	unsigned int i = 0, j = 0;
	int uflags, fd;
	*p = '\0';

	while (vfs->fsmap[i].prefix != NULL) {
		if (strcmp(vfs->fsmap[i].prefix, scpy) == 0) break;
		i++;
	}

	if (vfs->fsmap[i].prefix == NULL) {
		free(scpy);
		file->err = VFSERRINVALPATH;
		return file;
	}

	const char *base = vfs->fsmap[i].resolver();
	if (base == NULL) {
		free(scpy);
		file->err = VFSERRINVALPATH;
		return file;
	}

	const char *remaining = p + 1;
	unsigned long len = strlen(base) + strlen(remaining) + 2;
	char *rpath = malloc(len);
	if (rpath == NULL) {
		free(scpy);
		file->err = VFSERRINVALPATH;
		return file;
	}

	snprintf(rpath, len, "%s/%s", base, remaining);

	while (true) {
		if (vfs->fsinval[j] == NULL) break;
		if (strncmp(vfs->fsinval[j], rpath, strlen(vfs->fsinval[j])) == 0) return NULL;
		j++;
	}

	if (flags->read && flags->write) uflags = O_RDWR;
	else if (flags->read && !flags->write) uflags = O_RDONLY;
	else if (flags->write && !flags->read) uflags = O_WRONLY;
	else {
		free(scpy);
		file->err = VFSERRFLAGS;
		return file;
	}

	fd = open(rpath, uflags);
	if (fd == -1) {
		free(scpy);
		file->err = VFSERRINVALPATH;
		return file;
	}

	if (vfs->curropen >= vfs->maxopen) {
		close(fd);
		free(scpy);
		file->err = VFSERRCLOSE;
		return file;
	}

	file->fd = fd;
	file->size = vfsgetrsize(file);
	if (file->size == -1) {
		close(fd);
		free(scpy);
		file->err = VFSERRINTERNAL;
		return file;
	}

	/* allocate a vfd for it */
	for (word i = 0; i < vfs->maxopen; i++)
		if (vfs->open[i] == NULL) {
			vfs->open[i] = file;
			file->vfd = i;
		}

	vfs->curropen++;
	vfs->open[vfs->curropen] = file;

	file->realpath = rpath;
	file->vmpath = path;
	file->flags = *flags;

	return file;
}

unsigned long vfsgetrsize (struct file *file) {
	if (file == NULL) return 0;

	struct stat stat;
	if (fstat(file->fd, &stat) != 0) return -1;
	return (unsigned long)stat.st_size;
}

void vfsupdate (struct file *file) {
	if (file == NULL) return;

	file->size = vfsgetrsize(file);

	return;
}

struct file *vfsvfdmap (struct vfs *vfs, word vfd) {
	if (vfd > vfs->maxopen) return NULL;
	if (vfs->open[vfd] == NULL) return NULL;
	return vfs->open[vfd];
}

int vfsread (struct file *file, void *buff, dword size, dword offset) {
	if (file == 0) return -1;
	if (buff == 0) return -1;
	if (size == 0) return 0;

	vfsupdate(file);

	int ret = pread(file->fd, buff, size, offset);
	if (ret == -1) return -1;

	return ret;
}

int vfswrite (struct file *file, void *buff, dword size, dword offset) {
	if (file == 0) return -1;
	if (buff == 0) return -1;
	if (size == 0) return 0;

	vfsupdate(file);

	int ret = pwrite(file->fd, buff, size, offset);
	if (ret == -1) return -1;

	return ret;
}

void vfsmaptoflags (struct vfs *vfs, struct fsflags *flags, word flagsmap) {
	flags->read = 0;
	flags->write = 0;

	if (checkbit(1, 31) == 0) flags->read = 1;
	if (checkbit(1, 30) == 0) flags->write = 1;

	return;
}

word vfsflagstomap (struct vfs *vfs, struct fsflags *flags) {
	word word;

	if (flags->read == 1) setbit(&word, 31);
	if (flags->write == 1) setbit(&word, 30);

	return word;
}
