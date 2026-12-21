#include <libt/vfs.h>
#include <libt/string.h>
#include <stdio.h>

size_t fread (void *ptr, size_t size, size_t n, FILE *file) {
	if (file == NULL || size == 0 || n == 0) return(0);
	if (n > 0xFFFFFFFF / size) { file->err = 1; errno = EINVAL; return(0); }

	size_t total = size * n;
	bool b;
	word got;
	b, got = vfsread(file->vfd, (byte *)ptr, total, file->offset);
	if (!b) { file->err = 1; errno = EIO; return(0); }

	file->offset += got;
	if (got < total) file->eof = 1;
	return(got / size);
}

size_t fwrite (const void *ptr, size_t size, size_t n, FILE *file) {
	if (file == NULL || size == 0 || n == 0) return(0);
	if (n > 0xFFFFFFFF / size) { file->err = 1; errno = EINVAL; return(0); }

	bool b;
	word put;
	b, put = vfswrite(file->vfd, (byte *)ptr, size * n, file->offset);
	if (!b) { file->err = 1; errno = EIO; return(0); }

	file->offset += put;
	return(put / size);
}

/* SEEK_END is not supported: the VM can't report a file's size */
int fseek (FILE *file, long off, int whence) {
	if (file == NULL) { errno = EBADF; return(-1); }

	long base = 0;
	if (whence == SEEK_CUR) base = (long)file->offset;
	else if (whence != SEEK_SET) { errno = EINVAL; return(-1); }

	if (base + off < 0) { errno = EINVAL; return(-1); }

	file->offset = (dword)(base + off);
	file->eof = 0;
	return(0);
}

long ftell (FILE *file) {
	if (file == NULL) { errno = EBADF; return(-1); }
	return((long)file->offset);
}

void rewind (FILE *file) {
	if (file == NULL) return;
	fseek(file, 0, SEEK_SET);
	file->err = 0;
}

int feof (FILE *file) { return(file->eof); }
int ferror (FILE *file) { return(file->err); }

int remove (const char *path) {
	if (path == NULL) { errno = EINVAL; return(-1); }

	byte buff[lenofstr(path) + 8];
	fvpath(path, buff);

	bool b;
	word vfd;
	b, vfd = vfsopen(buff, VFSFLAGS_DEL);
	if (!b) b, vfd = vfsopen(buff, VFSFLAGS_DEL | VFSFLAGS_DIR);
	if (!b) { errno = EIO; return(-1); }

	vfsclose(vfd);
	return(0);
}
