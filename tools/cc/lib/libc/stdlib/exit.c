#include <libt/error.h>
#include <stdlib.h>

void exit (int code) {
	vmhalt();
	return; /* XXX never hit */
}
