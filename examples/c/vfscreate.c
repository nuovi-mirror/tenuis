#include <libt/vfs.h>
#include <libt/stdio.h>

void main (void) {
	bool ok;
	word vfd, err;
	byte buff[32];
	byte msg[32];

	/* VFSFLAGS_DIR | VFSFLAGS_CREAT makes the directory if it is missing */
	ok, vfd = vfsopen("%temp/tenuis-vfsdemo", VFSFLAGS_DIR | VFSFLAGS_CREAT);
	if (!ok) {
		sprint("could not create directory\n");
		return;
	}
	vfsclose(vfd);

	/* VFSFLAGS_CREAT alone makes a regular file */
	ok, vfd = vfsopen("%temp/tenuis-vfsdemo/hello.txt", VFSFLAGS_RW | VFSFLAGS_CREAT);
	if (!ok) {
		sprint("could not create file\n");
		return;
	}

	msg[0] = 'h'; msg[1] = 'i'; msg[2] = '!'; msg[3] = '\n';
	ok, err = vfswrite(vfd, &msg[0], 4, 0);
	if (!ok) {
		sprint("write failed\n");
		return;
	}

	ok, err = vfsread(vfd, &buff[0], 4, 0);
	buff[4] = '\0';
	vfsclose(vfd);
	sprint(buff);
}
