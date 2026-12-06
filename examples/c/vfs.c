#include <libt/vfs.h>
#include <libt/stdio.h>

void main (void) {
	byte buff[32];
	word vfd;
	_, vfd = vfsopen("%raw/tmp/vfsdemo.txt", VFSFLAGS_R);
	vfsread(vfd, &buff[0], 32, 0);
	buff[31] = '\0'; /* just in case it failed */
	sprint(buff);
}
