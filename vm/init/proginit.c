#include <stdio.h>
#include <stdlib.h>
#include "vm.h"
#include "vfs.h"
#include "perms.h"

static int readword (const char *p, word *out) {
	if (p == NULL || out == NULL) return 0;

	const unsigned char *from = (const unsigned char *)p;

	*out =  ((word)from[0] << 24) |
		((word)from[1] << 16) |
		((word)from[2] << 8)  |
		(word)from[3];

	return 1;
}

void proginit (struct vm *vm, const char *program, unsigned long long programsize) {
	word header[VMHEADERWORDS];

	if (programsize < VMHEADERWORDS * 4) {
		vm->errcode = VMERRCODEMALFORMEDINPUT;
		vm->errmsg = "Incomplete header!";
		error(vm);
	}

	for (unsigned int i = 0; i < VMHEADERWORDS; i++) {
		if (!readword(program + i * 4, &header[i])) {
			vm->errcode = VMERRCODEMALFORMEDINPUT;
			vm->errmsg = "Malformed bytecode!";
			error(vm);
		}
	}

	if (header[0] != VMMAGIC) {
		vm->errcode = VMERRCODEMALFORMEDINPUT;
		vm->errmsg = "malformed bytecode!";
		error(vm);
	}

	if (header[1] != VMVERSION) {
		vm->errcode = VMERRCODEMALFORMEDINPUT;
		vm->errmsg = "Malformed bytecode!";
		error(vm);
	}

	if (header[2] != VMHEADERWORDS) {
		vm->errcode = VMERRCODEMALFORMEDINPUT;
		vm->errmsg = "Malformed bytecode!";
		error(vm);
	}

	/* Extract header fields */
	word codesize 		= header[4 ];
	word datasize 		= header[5 ];
	word entry    		= header[6 ];
	word heapsize 		= header[8 ];
	word stackptr 		= header[9 ];
	unsigned int multi	= header[10];

	if (heapsize == 0 || codesize > heapsize || datasize > heapsize - codesize || entry >= codesize) {
		vm->errcode = VMERRCODEMALFORMEDINPUT;
		vm->errmsg = "Malformed bytecode!";
		error(vm);
	}

	/* zero words following the data: not in the file, calloc provides them */
	if (header[11] > heapsize - codesize - datasize) {
		vm->errcode = VMERRCODEMALFORMEDINPUT;
		vm->errmsg = "Malformed bytecode!";
		error(vm);
	}

	/* validate the file size */
	dword expected_words = (dword)VMHEADERWORDS + codesize + datasize;
	dword expected_bytes = expected_words * 4;

	if ((dword)programsize != expected_bytes) {
		vm->errcode = VMERRCODEMALFORMEDINPUT;
		vm->errmsg = "Malformed bytecode!";
		error(vm);
	}

	program += VMHEADERWORDS * 4;

	vm->heapsize = heapsize;
	vm->codesize = codesize;
	vm->datasize = datasize;
	vm->heap = calloc(1, vm->heapsize * sizeof(word));

	if (!vm->heap) {
		vm->errcode = VMERRCODEINTERNAL;
		vm->errmsg = "calloc() fail";
		error(vm);
	}

#ifndef NO_MEMGUARD
	/* default: code is read/execute, everything else read/write */
	for (int p = 0; p < VMNPERMS; p++) {
		vm->perms[p] = calloc(((dword)heapsize + 63) / 64, sizeof(dword));
		if (!vm->perms[p]) {
			vm->errcode = VMERRCODEINTERNAL;
			vm->errmsg = "calloc() fail";
			error(vm);
		}
	}
	for (int p = 0; p < 3; p++) {
		vm->uperms[p] = calloc(((dword)heapsize + 63) / 64, sizeof(dword));
		if (!vm->uperms[p]) {
			vm->errcode = VMERRCODEINTERNAL;
			vm->errmsg = "calloc() fail";
			error(vm);
		}
	}

	permset(vm, 0, codesize, VMPERM_R | VMPERM_X);
	permset(vm, codesize, (dword)heapsize - codesize, VMPERM_R | VMPERM_W);
#endif

	for (dword i = 0; i < (dword)codesize + datasize; i++) {
		if (!readword(program + i * 4, &vm->heap[i])) {
			vm->errcode = VMERRCODEINTERNAL;
			vm->errmsg = "reading failed";
			error(vm);
		}
	}

	psetmode(vm, 0);		/* boot in staff mode */
	vm->pc = entry;
	vm->halted = 0;
	timers_init(&vm->timers);
	vm->registers[63] = stackptr;
	vm->multi = multi;
}
