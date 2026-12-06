#ifndef vfs_h_
#define vfs_h_

#include <pthread.h>

#define VFSERRGENERIC 1		/* generic error */
#define VFSERRINVALPATH 2	/* invalid path */
#define VFSERRRESTRICTED 3	/* not allowed to be opened */
#define VFSERRINTERNAL 4	/* internal error */
#define VFSERRUSAGE 5		/* invalid usage of the handlers inside the vm*/
#define VFSERRFLAGS 6		/* invalid opening flags */
#define VFSERRCLOSE 7		/* too many files open */

struct fsmapper {
	const char *prefix;
	const char *(*resolver)(void);
};

struct fsflags {
	int read;
	int write;
};

struct vfs {
	struct fsmapper *fsmap;	/* vfs -> real path mapper */
	const char **fsinval;	/* files that cannot be opened */
	struct file **open;	/* open files; open[vfd] */
	unsigned int curropen;	/* current open file count */
	unsigned int maxopen;	/* max open file count */
	unsigned int err;	/* reason the last vfsopen failed (VFSERR*) */
	pthread_mutex_t lock;	/* threads share one vfs; hold this around any
				 * use of open[], files, vfsopen() or vfsclose() */
};

const char *resolver_home (void);
const char *resolver_temp (void);
const char *resolver_real (void);

struct file *vfsopen (const char *vfspath, struct vfs *vfs, struct fsflags *flags);
int vfsclose (struct vfs *vfs, struct file *file);
long vfsgetrsize (struct file *file);
void vfsupdate (struct file *file);
struct file *vfsvfdmap (struct vfs *vfs, word vfd);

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
