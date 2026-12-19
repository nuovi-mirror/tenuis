#include <libt/stdio.h>
#include <libt/math.h>
#include <libt/numbers.h>

#define MAX 16
#define MIN -8

void main (void) {
	byte fbuff[128];
	byte nbuff[16];

	for (word i = MIN; i < MAX; i++) {
		double sqrt = fpsqrt((double)i);
		wordtostr(nbuff, 16, i);
		doubletostr(fbuff, 128, sqrt, 53);
		print(tstdout, "Square root of ");
		print(tstdout, nbuff);
		print(tstdout, ": ");
		print(tstdout, fbuff);
		print(tstdout, "\n");
	}
}
