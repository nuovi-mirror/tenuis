#ifndef vfs_h_
#define vfs_h_

#include <pthread.h>
#include <stdbool.h>
#include "vm.h"

#define VFSERRGENERIC 1		/* generic error */
#define VFSERRINVALPATH 2	/* invalid path */
#define VFSERRRESTRICTED 3	/* not allowed to be opened */
#define VFSERRINTERNAL 4	/* internal error */
#define VFSERRUSAGE 5		/* invalid usage of the handlers inside the vm*/
#define VFSERRFLAGS 6		/* invalid opening flags */
#define VFSERRCLOSE 7		/* too many files open */

/* XXX some compilers refuse without these */
struct vfs;
struct file;

struct fsmapper {
	const char *prefix;
	const char *(*resolver)(struct vfs *vfs, struct file *file);
};

struct fsflags {
	bool read;		/* readable */
	bool write;		/* writable */
	bool dir;		/* directory */
	bool creat;		/* create it */
	bool enter;		/* enter the directory */
	bool del;		/* delete */
	bool stat;		/* get status word */
	bool err;		/* error on op-fail path */
};

struct fsstat {
	struct fsflags *flags; 	/* flags it is open with */
	word vfd;		/* the vfd of it */
	dword len;		/* the length of the file */
	bool file;		/* true if normal file */
	bool dir;		/* true if directory */
	char *vpath;		/* vfs path */
};

struct vfs {
	struct fsmapper *fsmap;	/* vfs -> real path mapper */
	const char **fsinval;	/* files that cannot be opened */
	struct file **open;	/* open files; open[vfd] */
	unsigned int curropen;	/* current open file count */
	unsigned int maxopen;	/* max open file count */
	unsigned int err;	/* reason the last vfsopen failed (VFSERR*) */
	char *cwd;		/* current directory to base %curr on (real path) */
	pthread_mutex_t lock;	/* threads share one vfs; hold this around any
				 * use of open[], files, vfsopen() or vfsclose() */
};

const char *resolver_home (struct vfs *vfs, struct file *file);
const char *resolver_temp (struct vfs *vfs, struct file *file);
const char *resolver_curr (struct vfs *vfs, struct file *file);
const char *resolver_real (struct vfs *vfs, struct file *file);

/* table management, see vm/init/vfsinit.c. each takes the vfs lock and
 * copies its strings, so the caller keeps ownership of its arguments.
 * return 0 on success, -1 on failure (bad argument or out of memory) */
int vfsaddbase (struct vfs *vfs, const char *prefix, vfs_resolver resolver);
int vfsaddrestrict (struct vfs *vfs, const char *path);
int vfsdefbases (struct vfs *vfs);
int vfsdefrestrict (struct vfs *vfs);

struct file *vfsopen (const char *vfspath, struct vfs *vfs, struct fsflags *flags);
int vfsclose (struct vfs *vfs, struct file *file);
long vfsgetrsize (struct file *file);
void vfsupdate (struct file *file);
struct file *vfsvfdmap (struct vfs *vfs, word vfd);
int vfsdirenter (struct vfs *vfs, struct file *file);

int vfsread (struct file *file, void *buff, dword size, dword offset);
int vfswrite (struct file *file, void *buff, dword size, dword offset);

void vfsmaptoflags (struct vfs *vfs, struct fsflags *flags, word map);
word vfsflagstomap (struct vfs *vfs, struct fsflags *flags);

/* UNIX implimentation */

struct file {
	const char *realpath;	/* host path */
	const char *vmpath;	/* VFS path */
	struct fsflags flags;	/* flags it was opened with */
	unsigned long size;	/* file size (may be stale) */
	unsigned int err;	/* error code; 0 for no error */
	word vfd;		/* the virtual file descriptor */
	int fd;			/* the UNIX file descriptor */
};

#endif
