#include <libt/vfs.h>
#include <stdlib.h>
#include <stdio.h>

int fclose (FILE *file) {
	if (file == null) {
		errno = EBADF;
		return(EOF);
	}

	/* the standard streams are static; there is nothing to close or free */
	if (file == stdin || file == stdout || file == stderr) return(0);

	if (!file->is_stream) vfsclose(file->vfd);
	free((void *)file);
	return(0);
}
