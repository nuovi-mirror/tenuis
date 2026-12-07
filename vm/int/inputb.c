#include "vm.h"
#include "../locks.c"
#include <stdio.h>
#include <termios.h>
#include <unistd.h>

void int_inputb (struct vm *vm) {
	wlockmem(vm);
	word base = rload(vm, 0);
	word len = rload(vm, 1);
	word n = 0;

	struct termios told, tnew;
	int tty = isatty(STDIN_FILENO);

	if (tty) {
		if (tcgetattr(0, &told) == -1) return;

		tnew = told;
		tnew.c_lflag &= ~(ICANON | ECHO);
		tnew.c_cc[VMIN] = 1;
		tnew.c_cc[VTIME] = 0;

		if (tcsetattr(0, TCSANOW, &tnew) == -1) return;
	}

	while (n < len) {
		int c = getchar();
		if (c == EOF || c == 0x04) break;
		if (tty) putchar((char)c);
		bwrite(vm, (base + n) / 4, (base + n) & 3u, (byte)c);
		n++;
	}

	if (n < len)		/* one EOF marker */
		bwrite(vm, (base + n) / 4, (base + n) & 3u, 0xFF);

	for (word p = n; p % 4 != 0; p++)
		bwrite(vm, (base + p) / 4, (base + p) & 3u, 0);

	fwlockmem(vm);

	rstore(vm, 1, n);	/* the length read */

	if (tty) tcsetattr(0, TCSANOW, &told);
}	
