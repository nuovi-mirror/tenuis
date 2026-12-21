#include <libt/vfs.h>
#include <libt/string.h>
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
		errno = ENOMEM;
		return(NULL);
	}

	byte buff[lenofstr(path) + 8];
	fvpath(path, buff);

	bool b;
	word vfd;

	/* no truncate flag, so "w" removes any old file first */
	if (mode[0] == 'w') {
		b, vfd = vfsopen(buff, VFSFLAGS_DEL);
		if (b) vfsclose(vfd);
		map = map | VFSFLAGS_CREAT;
	}

	b, vfd = vfsopen(buff, map);
	if (!b) {
		errno = EIO;
		free((void *)file);
		return(NULL);
	}

	file->vfd = vfd;
	return(file);
}
