#include <libt/vfs.h>
#include <libt/stdio.h>

void main (void) {
	bool ok;
	word vfd;

	/* a directory is not removed without the dir flag */
	ok, vfd = vfsopen("%temp/tenuis-vfsdemo", VFSFLAGS_DEL);
	if (ok) {
		sprint("bug: removed a directory without the dir flag\n");
		vfsclose(vfd);
		return;
	}
	sprint("dir without dir flag: refused\n");

	/* remove the file */
	ok, vfd = vfsopen("%temp/tenuis-vfsdemo/hello.txt", VFSFLAGS_DEL);
	if (!ok) {
		sprint("file: not removed\n");
		return;
	}
	vfsclose(vfd);
	sprint("file: removed\n");

	/* now the directory is empty, so it can go too */
	ok, vfd = vfsopen("%temp/tenuis-vfsdemo", VFSFLAGS_DIR | VFSFLAGS_DEL);
	if (!ok) {
		sprint("dir: not removed\n");
		return;
	}
	vfsclose(vfd);
	sprint("dir: removed\n");
}
