#include <libt/error.h>
#include <libt/stdio.h>

void main (void) {
	print(tstdout, "Bye!\n");
	vmhalt();
	print(tstdout, "Something went wrong!\n");
}
