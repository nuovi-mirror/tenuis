#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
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

struct file *fs_vfsopen (const char *path, struct vfs *vfs, struct fsflags *flags) {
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

	vfs->curropen++;
	vfs->open[vfs->curropen] = file;

	file->fd = fd;
	file->realpath = rpath;
	file->vmpath = path;

	return file;
}
