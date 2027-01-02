#include <libt/vfs.h>
#include <libt/string.h>
#include <libt/stdio.h>
#include <libt/memory.h>
#include <stdio.h>

/* the input interrupt zero pads to a multiple of 4 bytes, so read through
 * a buffer whose size is one, rather than straight into the caller's */
size_t fstreamread (byte *ptr, size_t total, FILE *file) {
	byte chunk[256];
	size_t done = 0;

	while (done < total) {
		size_t want = total - done;
		if (want > 256) want = 256;

		word got = ioread(file->stream, chunk, want);
		if (got > 0) copymemb(chunk, ptr + done, got);
		done += got;

		if (got < want) { file->eof = 1; break; }
	}

	return(done);
}

size_t freadraw (void *ptr, size_t size, size_t n, FILE *file) {
	if (file == NULL || size == 0 || n == 0) return(0);
	if (n > 0xFFFFFFFF / size) { file->err = 1; errno = EINVAL; return(0); }

	size_t total = size * n;

	if (file->is_stream) {
		if (file->stream != tstdin) { file->err = 1; errno = EBADF; return(0); }
		return(fstreamread((byte *)ptr, total, file) / size);
	}

	bool b;
	word got;
	b, got = vfsread(file->vfd, (byte *)ptr, total, file->offset);
	if (!b) { file->err = 1; errno = EIO; return(0); }

	file->offset += got;
	if (got < total) file->eof = 1;
	return(got / size);
}

size_t fread (void *ptr, size_t size, size_t n, FILE *file) {
	if (file == NULL || size == 0 || n == 0 || file->pushed == 0 || n > 0xFFFFFFFF / size)
		return(freadraw(ptr, size, n, file));

	byte *out = (byte *)ptr;
	out[0] = (byte)(file->pushed - 1);
	file->pushed = 0;

	return((1 + freadraw(out + 1, 1, size * n - 1, file)) / size);
}

int ungetc (int c, FILE *file) {
	if (file == NULL || c == EOF || file->pushed != 0) return(EOF);

	file->pushed = (int)(byte)c + 1;
	file->eof = 0;
	return((int)(byte)c);
}

size_t fwrite (const void *ptr, size_t size, size_t n, FILE *file) {
	if (file == NULL || size == 0 || n == 0) return(0);
	if (n > 0xFFFFFFFF / size) { file->err = 1; errno = EINVAL; return(0); }

	if (file->is_stream) {
		if (file->stream == tstdin) { file->err = 1; errno = EBADF; return(0); }
		if (!iowrite(file->stream, (const byte *)ptr, size * n)) { file->err = 1; errno = EIO; return(0); }
		return(n);
	}

	bool b;
	word put;
	b, put = vfswrite(file->vfd, (byte *)ptr, size * n, file->offset);
	if (!b) { file->err = 1; errno = EIO; return(0); }

	file->offset += put;
	return(put / size);
}

long ftell (FILE *file);

/* SEEK_END is not supported: the VM can't report a file's size */
int fseek (FILE *file, long off, int whence) {
	if (file == NULL) { errno = EBADF; return(-1); }

	if (file->is_stream) { errno = EINVAL; return(-1); }	/* not seekable */

	long base = 0;
	if (whence == SEEK_CUR) base = ftell(file);
	else if (whence != SEEK_SET) { errno = EINVAL; return(-1); }

	if (base + off < 0) { errno = EINVAL; return(-1); }

	file->offset = (dword)(base + off);
	file->pushed = 0;
	file->eof = 0;
	return(0);
}

long ftell (FILE *file) {
	if (file == NULL) { errno = EBADF; return(-1); }
	if (file->is_stream) { errno = EINVAL; return(-1); }
	long pos = (long)file->offset;
	if (file->pushed != 0) pos = pos - 1;
	return(pos);
}

void rewind (FILE *file) {
	if (file == NULL) return;
	if (!file->is_stream) fseek(file, 0, SEEK_SET);
	file->err = 0;
	file->pushed = 0;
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
