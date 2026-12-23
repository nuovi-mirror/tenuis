#include <libt/exit.h>
#include <stdlib.h>

void exit (int code) {
	int status = code;
	struct tresult r;
	r.data = (const byte *)&status;
	r.len = 4;
	vmexitr(&r, 1);
}
