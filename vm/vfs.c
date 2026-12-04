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
	if (path == NULL) return NULL;
	if (path[0] != '%') return NULL;
	if (vfs == NULL) return NULL;
	if (flags == NULL) return NULL;

	char *scpy = strdup(path);
	if (scpy == NULL) return NULL; 

	char *p = strchr(scpy, '/');
	if (p == NULL) { 
		free(scpy);
		return NULL;
	}

	struct file *file = (struct file *)malloc(sizeof(struct file));
	if (file == NULL) {
		free(scpy);
		return NULL;
	}

	unsigned int i = 0, j = 0, w = 0, k = 0;
	int uflags, fd;
	*p = '\0';

	while (vfs->fsmap[i].prefix != NULL) {
		if (strcmp(vfs->fsmap[i].prefix, scpy) == 0) break;
		i++;
	}

	if (vfs->fsmap[i].prefix == NULL) {
		free(scpy);
		free(file);
		return NULL;
	}

	const char *base = vfs->fsmap[i].resolver();
	if (base == NULL) {
		free(scpy);
		free(file);
		return NULL;
	}

	const char *remaining = p + 1;
	unsigned long len = strlen(base) + strlen(remaining) + 2;
	char *rpath = malloc(len);
	if (rpath == NULL) {
		free(scpy);
		free(file);
		return NULL;
	}

	snprintf(rpath, len, "%s/%s", base, remaining);

	while (true) {
		if (&vfs->fsinval[j] == NULL) break;
		if (strncmp(&vfs->fsinval[j], rpath, strlen(&vfs->fsinval[j])) == 0) return NULL;
		j++;
	}

	if (flags->read && flags->write) uflags = O_RDWR;
	else if (flags->read && !flags->write) uflags = O_RDONLY;
	else if (flags->write && !flags->read) uflags = O_WRONLY;
	else {
		free(scpy);
		free(file);
		return NULL;
	}

	fd = open(rpath, uflags);
	if (fd == -1) {
		free(scpy);
		free(file);
		return NULL;
	}

	if (vfs->maxopen >= vfs->curropen) {
		free(scpy);
		free(file);
		return NULL;
	}

	vfs->curropen++;
	vfs->open[vfs->curropen] = file;

	file->fd = fd;
	file->realpath = rpath;
	file->vmpath = path;

	return file;
}
