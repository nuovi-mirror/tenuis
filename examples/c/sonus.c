#include <stdio.h>
#include <libsonus/sonus.h>

/* half a second of a quiet square wave, about 440 Hz */
global word buf[48000];

int main (void) {
	bool ok;
	word ms, i;

	for (i = 0; i < 48000; i++)
		buf[i] = (i / 2 / 54) % 2 ? 0x08000000 : -0x08000000;

	ok, ms = sonus(buf, 48000);
	printf("ok=%d ms=%d\n", ok, ms);

	ok, ms = sonus(buf, 3);		/* odd size: fails */
	printf("ok=%d ms=%d\n", ok, ms);
	return 0;
}
