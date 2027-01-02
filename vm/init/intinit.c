#include <stdlib.h>
#include "vm.h"
#include "int.h"

void intinit(struct vm *vm) {
	if (vm == NULL) return;

	/* Interrupts */
	vm->interrupts = calloc(1, VMNINTERRUPTS * sizeof(*vm->interrupts));
	vm->interrupts[0] = int_print;
	vm->interrupts[1] = int_rand;
	vm->interrupts[2] = int_wordtostr;
	vm->interrupts[3] = int_input;
	vm->interrupts[4] = int_inputb;
	vm->interrupts[5] = int_printb;
	vm->interrupts[6] = int_sha256;
	vm->interrupts[7] = int_vfsopen;
	vm->interrupts[8] = int_vfsread;
	vm->interrupts[9] = int_vfswrite;
	vm->interrupts[10] = int_vfsclose;
	vm->interrupts[11] = int_timer;
	vm->interrupts[12] = int_args;
	vm->interrupts[13] = int_printstderrb;
	vm->interrupts[14] = int_exitr;
#ifdef TENUIS_GFX
	vm->interrupts[15] = int_gfxinfo;
	vm->interrupts[16] = int_gfxpresent;
#endif
	vm->interrupts[17] = int_inputb_noecho;
	vm->interrupts[18] = int_inflate;
	vm->interrupts[19] = int_utime;
#ifdef TENUIS_AUDIO
	vm->interrupts[20] = int_audio;
#endif
	inflateinit(vm);

	/* nothing is denied to user mode until intdis* says so */
	vm->intdeny = calloc(VMNINTERRUPTS / 64, sizeof(*vm->intdeny));
}
