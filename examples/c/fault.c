#include <libt/stdio.h>
#include <libt/fault.h>

/* fault handler for divide by zero */
word fdbz (word code, word pc, word mode, word next, word a, word b, word c) {
	sprint("Fault: Divide by zero!");
	sprint("Attempting to reocver");
	return FSKIP;
}

void main (void) {
	fset(FCDBZ, fdbz);
	word x = 1 / 0;
	sprint("got here");
	return;
}
