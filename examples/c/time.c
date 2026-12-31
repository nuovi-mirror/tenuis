#include <libt/time.h>
#include <libt/numbers.h>
#include <libt/stdio.h>

void main (void) {
	byte buff[128];
	struct timestruct tm;

	unsigned dword epoch = uepoch();
	uepochtotm(&tm, epoch);
	tstostr(buff, 128, &tm);

	sprint(buff);
	return;
}
