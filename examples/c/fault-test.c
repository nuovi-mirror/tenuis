/* an explicit fault */
#include <libt/stdio.h>

void main (void) {
	sprint("a");
	sprint("b");
	word x = 1 / 0;
}
