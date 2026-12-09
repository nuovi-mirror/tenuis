#include <libt/stdio.h>
#include <stdio.h>

int putchar (int c) {
	byte b = (byte)c;
	iowrite(tstdout, &b, 1);
	return(0);
}
		
