#include <libsors/nullam.h>
#include <libt/stdio.h>
#include <stdio.h>

const byte hex[] = "0123456789abcdef";

void printh (const byte *str, const byte *msg) {
	byte hash[32];
	sha256((word *)hash, str, lenofstr(str));

	printf("%s: ", msg);


	for (word i = 0; i < 32; i++) {
		word b = hash[i] & 255;
		printf("%c%c", hex[b >> 4], hex[b & 15]);
	}

	printf("\n");
}

void main (void) {

	printf("%s          : %s\n", "Expected", "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
	printh("", "Got (\"\")          ");

	printf("%s          : %s\n", "Expected", "ca978112ca1bbdcafac231b39a23dc4da786eff8147c4e72b9807785afee48bb");
	printh("a", "Got (\"a\")         ");

	printf("%s          : %s\n", "Expected", "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
	printh("abc", "Got (\"abc\")       ");

	printf("%s          : %s\n", "Expected", "2cf24dba5fb0a30e26e83b2ac5b9e29e1b161e5c1fa7425e73043362938b9824");
	printh("hello", "Got (\"hello\")     ");
}
