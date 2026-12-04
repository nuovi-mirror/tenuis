#ifndef fs_h_
#define fs_h_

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
	const char *realpath;
	const char *vmpath;
	struct fsflags *flags;
	unsigned long size;
	int fd;
};

#endif
