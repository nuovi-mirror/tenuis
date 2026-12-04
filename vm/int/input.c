#include "vm.h"
#include "../locks.c"
#include <stdio.h>
#include <termios.h>
#include <unistd.h>

void int_input (struct vm *vm) {
	wlockmem(vm);
	word base = rload(vm, 0);
	word len = rload(vm, 1);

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

	for (word i = 0; i < len; i++) {
		for (word j = 0; j < 4; j++) {
			byte c = (byte)getchar();
			putchar((char)c);
			bwrite(vm, base, j, c);
		}
	base++;
	}

	fwlockmem(vm);

	if (tty) tcsetattr(0, TCSANOW, &told);
}	
