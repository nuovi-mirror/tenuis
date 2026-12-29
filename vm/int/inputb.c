#include "vm.h"
#include "../locks.c"
#include <stdio.h>
#include <termios.h>
#include <unistd.h>
#include <sys/stat.h>

#ifdef TENUIS_GFX
int gfx_getc (void);

/* piped or redirected input wins over the window */
static int redirected (void) {
	struct stat st;
	return !fstat(0, &st) && (S_ISFIFO(st.st_mode) || S_ISREG(st.st_mode) || S_ISSOCK(st.st_mode));
}
#endif

/* lock only to store, never while waiting, so other threads keep running */
static void store (struct vm *vm, word addr, byte c) {
	wlockmem(vm);
	bwrite(vm, addr / 4, addr & 3u, c);
	fwlockmem(vm);
}

static void readbytes (struct vm *vm, int echo) {
	word base = rload(vm, 0);
	word len = rload(vm, 1);
	word n = 0;

	struct termios told, tnew;
	int tty = isatty(0);

	if (tty) {
		if (tcgetattr(0, &told) == -1) return;

		tnew = told;
		tnew.c_lflag &= ~(ICANON | ECHO);
		tnew.c_cc[VMIN] = 1;
		tnew.c_cc[VTIME] = 0;

		if (tcsetattr(0, TCSANOW, &tnew) == -1) return;
	}

	while (n < len) {
		int c = -1;
		int window = 0;
#ifdef TENUIS_GFX
		if (!redirected()) window = (c = gfx_getc()) >= 0;
#endif
		if (!window) c = getchar();
		if (c == EOF || (echo && tty && !window && c == 0x04)) break;
		if (echo && tty && !window) putchar((char)c);
		store(vm, base + n, (byte)c);
		n++;
	}

	if (n < len)		/* one EOF marker */
		store(vm, base + n, 0xFF);

	for (word p = n; p % 4 != 0; p++)
		store(vm, base + p, 0);

	rstore(vm, 1, n);	/* the length read */

	if (tty) tcsetattr(0, TCSANOW, &told);
}

void int_inputb (struct vm *vm) {
	readbytes(vm, 1);
}

/* no echo, and Ctrl-D is passed through as data */
void int_inputb_noecho (struct vm *vm) {
	readbytes(vm, 0);
}
