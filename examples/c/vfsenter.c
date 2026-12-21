#include <libt/vfs.h>
#include <libt/stdio.h>

/* makes a directory under %temp and enters it, after which %curr is that
 * directory. closing the vfd that the open returned does not leave it. */
void main (void) {
	bool ok;
	word vfd, n;
	byte buff[8];
	byte msg[8];

	/* DIR | CREAT makes it if it is missing, ENTER makes it current */
	ok, vfd = vfsopen("%temp/tenuis-enterdemo", VFSFLAGS_DIR | VFSFLAGS_CREAT | VFSFLAGS_ENTER);
	if (!ok) {
		sprint("could not enter directory\n");
		return;
	}
	vfsclose(vfd);

	/* this lands in %temp/tenuis-enterdemo/note.txt */
	ok, vfd = vfsopen("%curr/note.txt", VFSFLAGS_RW | VFSFLAGS_CREAT);
	if (!ok) {
		sprint("could not make note.txt\n");
		return;
	}
	msg[0] = 'i'; msg[1] = 'n'; msg[2] = '!'; msg[3] = '\n';
	ok, n = vfswrite(vfd, &msg[0], 4, 0);
	ok, n = vfsread(vfd, &buff[0], 4, 0);
	buff[4] = '\0';
	vfsclose(vfd);
	sprint(buff);

	/* tidy up so this can be run again: the file through %curr, then the
	 * directory itself (removing the directory you are in is allowed) */
	ok, vfd = vfsopen("%curr/note.txt", VFSFLAGS_DEL);
	if (ok) vfsclose(vfd);
	ok, vfd = vfsopen("%temp/tenuis-enterdemo", VFSFLAGS_DIR | VFSFLAGS_DEL);
	if (ok) vfsclose(vfd);
}
