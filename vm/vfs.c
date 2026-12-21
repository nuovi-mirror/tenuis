#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <errno.h>
#include <stdint.h>
#include <time.h>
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
#ifndef O_DIRECTORY
#define O_DIRECTORY 0	/* the S_ISDIR check below still applies */
#endif
#ifndef O_NOFOLLOW
#define O_NOFOLLOW 0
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

static char *realnew (const char *rpath, int *dirslash) {
	char *tmp, *leaf, *parent, *out = NULL;
	size_t n, len;

	*dirslash = 0;
	tmp = strdup(rpath);
	if (tmp == NULL) return NULL;

	n = strlen(tmp);
	while (n > 1 && tmp[n - 1] == '/') {
		tmp[--n] = '\0';
		*dirslash = 1;
	}

	leaf = strrchr(tmp, '/');
	if (leaf == NULL) goto out;
	*leaf++ = '\0';
	if (leaf[0] == '\0' || strcmp(leaf, ".") == 0 || strcmp(leaf, "..") == 0)
		goto out;

	parent = realpath(tmp[0] == '\0' ? "/" : tmp, NULL);
	if (parent == NULL) goto out;

	len = strlen(parent) + strlen(leaf) + 2;
	out = malloc(len);
	if (out != NULL)
		snprintf(out, len, "%s%s%s", parent,
		    strcmp(parent, "/") == 0 ? "" : "/", leaf);
	free(parent);

out:
	free(tmp);
	return out;
}

static struct file *vfsopenpath (const char *path, struct vfs *vfs, struct fsflags *flags) {
	struct file *file = NULL;
	char *scpy = NULL, *rpath = NULL, *rbase = NULL, *real = NULL;
	char *vmpath = NULL;
	const char *base, *remaining;
	unsigned int err = VFSERRGENERIC;
	unsigned int i, slot;
	int uflags, fd = -1;
	int creating = 0, created = 0, dirslash = 0;
	char *newcwd = NULL;	/* the directory to enter, made before anything is created */
	struct stat st;
	char *p;

	if (vfs == NULL) return NULL;
	if (path == NULL || flags == NULL) { err = VFSERRUSAGE; goto fail; }
	if (path[0] != '%') { err = VFSERRINVALPATH; goto fail; }
	if (vfs->curropen >= vfs->maxopen) { err = VFSERRCLOSE; goto fail; }

	if (flags->enter && (!flags->dir || flags->del)) { err = VFSERRFLAGS; goto fail; }

	if (flags->dir) {
		if (flags->write) { err = VFSERRFLAGS; goto fail; }
		uflags = O_RDONLY | O_DIRECTORY;
	} else if (flags->read && flags->write) uflags = O_RDWR;
	else if (flags->read) uflags = O_RDONLY;
	else if (flags->write) uflags = O_WRONLY;
	else if (flags->del) uflags = O_RDONLY;	/* only removing; nothing to read or write */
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
	if (real == NULL) {
		/* only a missing final component can be created */
		if (errno != ENOENT || !flags->creat) { err = VFSERRINVALPATH; goto fail; }

		real = realnew(rpath, &dirslash);
		if (real == NULL) { err = VFSERRINVALPATH; goto fail; }
		if (dirslash && !flags->dir) { err = VFSERRINVALPATH; goto fail; }
		creating = 1;
	}

	/* must stay inside the directory its prefix maps to */
	if (!pathwithin(real, rbase)) { err = VFSERRRESTRICTED; goto fail; }

	for (i = 0; vfs->fsinval[i] != NULL; i++)
		if (pathblocked(real, vfs->fsinval[i])) {
			err = VFSERRRESTRICTED;
			goto fail;
		}

	/* get everything that can fail for lack of resources out of the way
	 * before anything is created on the host, so there is little to undo */
	for (slot = 0; slot < vfs->maxopen; slot++)
		if (vfs->open[slot] == NULL) break;
	if (slot == vfs->maxopen) { err = VFSERRCLOSE; goto fail; }

	file = calloc(1, sizeof(struct file));
	vmpath = strdup(path);
	if (file == NULL || vmpath == NULL) { err = VFSERRINTERNAL; goto fail; }

	if (flags->enter) {
		newcwd = strdup(real);
		if (newcwd == NULL) { err = VFSERRINTERNAL; goto fail; }
	}

	if (creating && flags->dir) {
		if (mkdir(real, 0700) != 0) { err = VFSERRGENERIC; goto fail; }
		created = 1;
		fd = open(real, uflags | O_NOFOLLOW | O_CLOEXEC);
	} else if (creating) {
		/* O_EXCL: never follows a symlink sitting at the final component */
		fd = open(real, uflags | O_CREAT | O_EXCL | O_NONBLOCK | O_CLOEXEC, 0600);
		if (fd != -1) created = 1;
	} else {
		fd = open(real, uflags | O_NONBLOCK | O_CLOEXEC);
	}
	if (fd == -1) {
		if (creating) err = VFSERRGENERIC;
		else if (errno == EISDIR || (flags->dir && errno == ENOTDIR))
			err = VFSERRRESTRICTED;
		else err = VFSERRINVALPATH;
		goto fail;
	}

	if (fstat(fd, &st) != 0) { err = VFSERRINTERNAL; goto fail; }
	if (flags->dir ? !S_ISDIR(st.st_mode) : !S_ISREG(st.st_mode)) {
		err = VFSERRRESTRICTED;
		goto fail;
	}

	if (flags->del) {
		struct stat cur;

		/* the name must still be the object that was just opened */
		if (lstat(real, &cur) != 0 || cur.st_dev != st.st_dev ||
		    cur.st_ino != st.st_ino) {
			err = VFSERRGENERIC;
			goto fail;
		}
		if ((flags->dir ? rmdir(real) : unlink(real)) != 0) {
			err = VFSERRGENERIC;
			goto fail;
		}
		created = 0;		/* already gone */
	}

	file->fd = fd;
	file->vfd = slot;
	file->size = flags->dir ? 0 : (unsigned long)st.st_size;
	file->err = 0;
	file->flags = *flags;
	file->realpath = real;		/* the file owns these now */
	file->vmpath = vmpath;

	vfs->open[slot] = file;
	vfs->curropen++;

	/* nothing can fail from here, so the current directory only ever
	 * changes if the whole open worked */
	if (newcwd != NULL) {
		free(vfs->cwd);
		vfs->cwd = newcwd;
	}

	free(scpy);
	free(rpath);
	free(rbase);
	return file;

fail:
	if (fd != -1) close(fd);
	if (created) {		/* don't leave behind what this open made */
		if (flags->dir) rmdir(real);
		else unlink(real);
	}
	free(scpy);
	free(rpath);
	free(rbase);
	free(real);
	free(vmpath);
	free(file);
	free(newcwd);
	vfs->err = err;
	return NULL;
}

/* a random vfs path in %temp for an anonymous file */
static void anonpath (char *buf, size_t n) {
	unsigned char r[8];
	ssize_t got = -1;
	int fd = open("/dev/urandom", O_RDONLY | O_CLOEXEC);

	if (fd != -1) {
		got = read(fd, r, sizeof(r));
		close(fd);
	}
	if (got != (ssize_t)sizeof(r)) {
		/* no entropy device. O_EXCL keeps this safe regardless, the
		 * name only has to differ from one try to the next */
		struct timespec ts;
		unsigned long long x;

		clock_gettime(CLOCK_REALTIME, &ts);
		x = ((unsigned long long)ts.tv_nsec << 20) ^ (unsigned long long)ts.tv_sec ^
		    ((unsigned long long)getpid() << 40) ^ (unsigned long long)(uintptr_t)&ts;
		for (size_t i = 0; i < sizeof(r); i++) r[i] = (unsigned char)(x >> (8 * i));
	}

	snprintf(buf, n, "%%temp/tenuis-anon-%02x%02x%02x%02x%02x%02x%02x%02x",
	    r[0], r[1], r[2], r[3], r[4], r[5], r[6], r[7]);
}

#define VFSANONTRIES 4	/* names to try if one is already taken */

struct file *vfsopen (const char *path, struct vfs *vfs, struct fsflags *flags) {
	struct file *file = NULL;
	struct fsflags real;
	char vpath[64];

	if (vfs == NULL) return NULL;
	if (flags == NULL || !flags->anon) return vfsopenpath(path, vfs, flags);

	if (!flags->creat || flags->dir || flags->del ||
	    (!flags->read && !flags->write)) {
		vfs->err = VFSERRFLAGS;
		return NULL;
	}

	real = *flags;
	real.anon = false;
	real.creat = true;
	real.del = true;

	for (int i = 0; i < VFSANONTRIES; i++) {
		anonpath(vpath, sizeof(vpath));
		file = vfsopenpath(vpath, vfs, &real);
		if (file != NULL || vfs->err != VFSERRGENERIC) break;
	}

	if (file != NULL) file->flags = *flags;	/* report what was asked for */
	return file;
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
	flags->anon = checkbit(flagsmap, 23) ? 1 : 0;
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
	if (flags->anon) setbit(&map, 23);

	return map;
}
