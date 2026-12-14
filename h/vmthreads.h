#ifndef h_vmthreads_
#define h_vmthreads_

#include "vm.h"

struct vmtarg {
	struct vm *vm;
	word pc;
	word sp;
	struct mmstate *mm;	/* the child's own copy of the parent's memory maps */
};

void vmtnew (struct vm *vm, word sp, word pc);

#endif
