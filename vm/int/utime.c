#include "vm.h"
#include "../locks.c"
#include <time.h>

void int_utime (struct vm *vm) {
	time_t ttime = time(NULL);

	dword vtime = (dword)ttime;
	word vtime_high = (word)(ttime >> 32);
	word vtime_low = (word)(ttime & 0xFFFFFFFFULL);

	rstore(vm, 0, vtime_high);
	rstore(vm, 1, vtime_low);

	return;
}
