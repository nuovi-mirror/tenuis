#include "vm.h"
#include "../locks.c"
#include <time.h>

void int_utime (struct vm *vm) {
	time_t now = time(NULL);
	struct tm local;
	localtime_r(&now, &local);
	time_t ttime = timegm(&local);
	dword vtime = (dword)ttime;

	rstore(vm, 0, (word)(vtime >> 32));
	rstore(vm, 1, (word)vtime);

	return;
}
