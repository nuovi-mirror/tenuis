#include <libt/string.h>

byte asciiupper (byte c) {
	if (c < 97 || c > 122) return(c);
	return(c - 32);
}
