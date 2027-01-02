#ifndef h_int_
#define h_int_

#include "vm.h"

void int_print 		(struct vm *vm);
void int_rand 		(struct vm *vm);
void int_wordtostr 	(struct vm *vm);
void int_input		(struct vm *vm);
void int_inputb		(struct vm *vm);
void int_inputb_noecho	(struct vm *vm);
void int_printb		(struct vm *vm);
void int_printstderrb	(struct vm *vm);
void int_exitr		(struct vm *vm);
void int_sha256		(struct vm *vm);
void int_inflate	(struct vm *vm);
void inflateinit	(struct vm *vm);
void inflatefree	(struct vm *vm);
void int_vfsopen	(struct vm *vm);
void int_vfsread	(struct vm *vm);
void int_vfswrite	(struct vm *vm);
void int_vfsclose	(struct vm *vm);
void int_timer		(struct vm *vm);
void int_args		(struct vm *vm);
void int_utime		(struct vm *vm);

#ifdef TENUIS_AUDIO
void int_audio		(struct vm *vm);
#endif

#ifdef TENUIS_GFX
void int_gfxinfo 	(struct vm *vm);
void int_gfxpresent 	(struct vm *vm);
#endif

#endif
