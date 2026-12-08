#include <libt/vfs.h>
#include <stdlib.h>
#include <stdio.h>

FILE *fopen (const char *path, const char *mode) {
	if (path == NULL || mode == NULL) {
		errno = EINVAL;
		return(NULL);
	}

	word map = fmodetomap(mode);
	if (map == -1) {
		errno = EINVAL;
		return(NULL);
	}

	struct FILE *file = (struct FILE *)calloc(1, sizeof(struct FILE));
	if (file == NULL) {
		errno = EINTERNAL;	/* XXX this behavior is not ISO */
		return(NULL);
	}

	bool b;
	word vfd;

	b, vfd = vfsopen(path, map);
	if (!b) {
		errno = EINTERNAL;	/* XXX this behavior is not ISO */
		free((void *)file);
		return(NULL);
	}

	file->vfd = vfd;
	return(file);
}
