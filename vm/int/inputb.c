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
		putchar((char)c);
		bwrite(vm, (base + n) / 4, (base + n) & 3u, (byte)c);
		n++;
	}

	for (word p = n; p % 4 != 0; p++)
		bwrite(vm, base + p / 4, p % 4, 0);

	fwlockmem(vm);

	if (tty) tcsetattr(0, TCSANOW, &told);
}	
