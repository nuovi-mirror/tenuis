f_timer_init:			; word timer_init (word ms, timer_fn fn, byte *arg)
				; returns an id from 1 to 16, or 0 on failure
				; only r0-r4 are touched
	popr r4			; return address
	popr r0			; argument count not needed
	popr r0			; word ms
	popr r1			; function pointer
	popr r2			; byte *arg
	pushr r4		; keep the return address on the stack
	pushr r2		; with arg above it
	fjmpzrl r1, __libt_timer_fail
	loadlr 0, r2		; slot
	loadlr __libt_timer_fns, r3
__libt_timer_find:
	loadxrrr r3, r2, r4
	fjmpzrl r4, __libt_timer_claim
	addlrr 1, r2, r2
	fjmpnerll r2, 16, __libt_timer_find
	jmpl __libt_timer_full
__libt_timer_claim:		; no backward jump since the slot was read,
	storexrrr r1, r3, r2	; so no handler can take it in between
	popr r4			; arg
	loadlr __libt_timer_args, r1
	storexrrr r4, r1, r2
	addlrr 1, r2, r1	; id = slot + 1
	pushl __libt_timer_entry
	pushr r1
	pushr r0
	intl 11
	popr r0			; status
	fjmpzrl r0, __libt_timer_ok
	loadlr 0, r4
	storexrrr r4, r3, r2	; release the slot
	jmpl __libt_timer_fail
__libt_timer_full:		; arg is still on the stack
	popr r4
__libt_timer_fail:
	popr r4
	pushl 0
	pushl 1
	jmpr r4
__libt_timer_ok:
	popr r4
	pushr r1
	pushl 1
	jmpr r4

__libt_timer_entry:		; stack, top first: id, elapsed, return address
	savesll 0, 61		; the VM saves nothing, so save it all
	dwsavesll 0, 15		; (62 + 32 = 94 words)
	subrlr r63, 94, r1
	loadfhirr r1, r0	; r0 = id
	subrlr r63, 95, r1
	loadfhirr r1, r5	; r5 = elapsed
	subrlr r0, 1, r1	; slot
	loadlr __libt_timer_fns, r2
	loadxrrr r2, r1, r3	; the function
	loadlr __libt_timer_args, r4
	loadxrrr r4, r1, r6	; arg
	loadlr 0, r4
	storexrrr r4, r2, r1	; free the slot so fn can start a new timer
	addrrr r1, r1, r1	; info is two words per slot
	loadlr __libt_timer_info, r2
	addrrr r2, r1, r2
	storexrrr r0, r2, r4	; info.id
	loadlr 1, r4
	storexrrr r5, r2, r4	; info.elapsed
	pushr r6		; argument 2: byte *arg
	pushr r2		; argument 1: struct timer_info *info
	pushl 2			; argument count
	pushl __libt_timer_back
	jmpr r3
__libt_timer_back:
	popr r1			; return count, 0 for void
	subrrr r63, r1, r63
	dwrestsll 0, 15
	restsll 0, 61
	subrlr r63, 2, r63	; drop id and elapsed without using a register
	jmps

.data
__libt_timer_fns:	.word x16 0
__libt_timer_args:	.word x16 0
__libt_timer_info:	.word x32 0
