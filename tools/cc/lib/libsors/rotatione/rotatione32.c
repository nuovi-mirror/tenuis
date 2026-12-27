#include <libsors/rotatione.h>

word rotatione32 (byte dir, word x, word n) {
	n = n & 31;
	if (dir == 'l') return (x << n) | ((unsigned word)x >> ((32 - n) & 31));
	else return ((unsigned word)x >> n) | (x << ((32 - n) & 31));
}
