#include <libt/stdio.h>
#include <libt/fault.h>

/* fault handler for divide by zero */
word fdbz (word code, word pc, word mode, word a, word b, word c) {
	fnoret();
	sprint("Divide by zero!");
	return FABORT;
}

void main (void) {
	fset(FCDBZ, fdbz);
	word x = 1 / 0;
}
