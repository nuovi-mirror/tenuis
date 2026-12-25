#include <libt/vfs.h>
#include <libt/stdio.h>
#include <libt/error.h>

void main (void) {
	bool ok;
	word vfd;

	/* a directory is not removed without the dir flag */
	ok, vfd = vfsopen("%temp/tenuis-vfsdemo", VFSFLAGS_DEL);
	declare(!ok, "bug: removed a dir without the dir flag");
	sprint("dir without dir flag: refused\n");

	/* remove the file */
	ok, vfd = vfsopen("%temp/tenuis-vfsdemo/hello.txt", VFSFLAGS_DEL);
	declare(!ok, "file not removed");
	vfsclose(vfd);
	sprint("file: removed\n");

	/* now the directory is empty, so it can go too */
	ok, vfd = vfsopen("%temp/tenuis-vfsdemo", VFSFLAGS_DIR | VFSFLAGS_DEL);
	declare(ok, "dir not removed");
	vfsclose(vfd);
	sprint("dir: removed\n");
}
