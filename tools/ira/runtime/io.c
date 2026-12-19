#include <libt/stdio.h>
#include <libt/numbers.h>
#include "string.h"

void ira__io_print(byte *s) { print(tstdout, s); }
void ira__io_println(byte *s) { print(tstdout, s); print(tstdout, "\n"); }
void ira__io_printint(word n) { byte b[128]; wordtostr(b, 128, n); print(tstdout, b); }
void ira__io_read(byte *s, word n) { input(s, n); }
void ira__io_readline(byte *s, word n) { inputl(s, n); }


void ira__io_printfloat(double x, word p) {
	byte b[128];
	ira__str_fromfloat(b, 128, x, p);
	print(tstdout, b);
}

