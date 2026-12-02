#include <libt/stdio.h>

void sprint (const byte *msg) {
	if (msg == null) return;
	print(tstdout, msg);
	print(tstdout, "\n");
}
