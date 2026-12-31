#include "vm.h"
#include "../locks.c"
#include <time.h>

void int_utime (struct vm *vm) {
	word t = rload(vm, 0);
	time_t now = time(NULL);
	time_t ttime;
	struct tm local;

	if (t == 1) { /* UNIX epoch */
		ttime = now;
	} else if (t == 2) { /* UNIX epoch offset by local time */
		localtime_r(&now, &local);
		ttime = timegm(&local);
	} else ttime = (time_t)0; /* invalid */

	dword vtime = (dword)ttime;

	rstore(vm, 0, (word)(vtime >> 32));
	rstore(vm, 1, (word)vtime);

	return;
}
