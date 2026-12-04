#ifndef fs_h_
#define fs_h_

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
	struct file **open;	/* open files */

	unsigned int curropen;	/* current open file count */
	unsigned int maxopen;	/* max open file count */
};

const char *resolver_home (void);
const char *resolver_temp (void);
const char *resolver_real (void);

/* UNIX implimentation */

struct file {
	const char *realpath;	/* host path */
	const char *vmpath;	/* VFS path */
	struct fsflags *flags;	/* flags it was opened with */
	unsigned long size;	/* file size (may be stale) */
				/* error information */
	unsigned int err;	/* error code; 0 for no error */
				/* platform-specific */
	int fd;			/* UNIX file descriptor */

};

#endif
