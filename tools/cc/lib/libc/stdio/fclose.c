#include <libt/vfs.h>
#include <stdlib.h>
#include <stdio.h>

int fclose (FILE *file) {
	if (file == null) {
		errno = EBADF;
		return(EOF);
	}

	vfsclose(file->vfd);
	free((void *)file);
	return(0);
}
