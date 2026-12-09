#include <libt/string.h>

byte asciilower (byte c) {
	if (c < 65 || c > 90) return(c);
	return(c + 32);
}
