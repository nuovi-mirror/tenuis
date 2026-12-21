#include <libt/vfs.h>
#include <libt/stdio.h>

void main (void) {
	bool ok;
	word vfd, n;
	byte buff[8];
	byte msg[8];

	ok, vfd = vfsopen("", VFSFLAGS_RW | VFSFLAGS_CREAT | VFSFLAGS_ANON);
	if (!ok) {
		sprint("could not make a scratch file\n");
		return;
	}

	msg[0] = 'a'; msg[1] = 'n'; msg[2] = 'o'; msg[3] = 'n'; msg[4] = '\n';
	ok, n = vfswrite(vfd, &msg[0], 5, 0);
	ok, n = vfsread(vfd, &buff[0], 5, 0);
	buff[5] = '\0';
	vfsclose(vfd);
	sprint(buff);
}
