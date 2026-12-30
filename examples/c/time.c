#include <libt/time.h>
#include <libt/numbers.h>
#include <libt/stdio.h>

void main (void) {
	byte buff[128];
	unsigned dword time = uepoch();
	wordtostr(buff, 128, time);
	sprint(buff);
}
