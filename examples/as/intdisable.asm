; intdisable.asm - intdisl/intdisr/intenl/intenr: deny interrupts to user mode
; PASS: every test prints ok!, then PASS!!!
heap 1024
stack 512
entry start

start:
	loadlh on_mal, idt_mal
	loadlh on_inval, idt_inval
	loadlh on_div, idt_div
	loadlr idt, r62

	; T1: staff mode can still call an interrupt it disabled
	printl "T1: "
	intdisl 2			; literal form
	loadlr 1, r6
	intdisr r6			; register form
	loadlr 7, r0
	loadlr buf1, r1
	loadlr 2, r2
	intl 2				; wordtostr: writes "7"
	fjmpzrl r0, bad
	loadhr buf1, r3
	fjmpnerll r3, 922746880, bad	; "7\0\0\0"
	loadhr ninval, r3
	fjmpnerll r3, 0, bad
	printl "ok!\n"

	; T2: an interrupt number outside the table faults (invalid interrupt)
	printl "T2: "
	intdisl 256
	intenl 256
	loadhr ninval, r3
	fjmpnerll r3, 2, bad
	loadlh 0, ninval
	printl "ok!\n"

	dropl user

user:
	; start a timer while interrupt 11 is still allowed (see T8)
	pushl on_tick
	pushl 1
	pushl 20
	intl 11
	popr r1
	loadrh r1, tstatus

	; T3: user mode cannot call interrupt 2; the call faults, writes nothing
	printl "T3: "
	loadlr 7, r0
	loadlr buf2, r1
	loadlr 2, r2
	intl 2
	loadhr ninval, r3
	fjmpnerll r3, 1, bad
	loadhr buf2, r3
	fjmpnerll r3, 0, bad
	printl "ok!\n"

	; T4: same for interrupt 1, which was denied with the register form
	printl "T4: "
	loadlr buf2, r0
	loadlr 0, r1
	intl 1
	loadhr ninval, r3
	fjmpnerll r3, 2, bad
	printl "ok!\n"

	; T5: an interrupt which was not denied still works (prints ok!)
	printl "T5: "
	mulllr msg_ok, 4, r0
	loadlr 4, r1
	intl 5
	loadhr ninval, r3
	fjmpnerll r3, 2, bad

	; T6: user mode cannot use any of the four opcodes, and the
	; interrupts stay denied afterwards
	printl "T6: "
	intdisl 5			; each of these faults (malformed input)
	loadlr 2, r6
	intenr r6
	intenl 2
	intdisr r6
	loadhr nmal, r3
	fjmpnerll r3, 4, bad
	loadlr buf2, r1
	loadlr 2, r2
	intl 2				; still denied
	loadhr ninval, r3
	fjmpnerll r3, 3, bad
	mulllr msg_ok, 4, r0		; and 5 was not denied by the attempt
	loadlr 4, r1
	intl 5
	loadhr ninval, r3
	fjmpnerll r3, 3, bad

	; T7: the handler (staff mode) re-enables 2 and 1, and re-enabling
	; 9, which was never denied, does nothing
	printl "T7: "
	loadlr 10, r1
	loadlr 0, r2
	divrrr r1, r2, r3		; handler runs intenl/intenr, denies 11
	loadlr 7, r0
	loadlr buf2, r1
	loadlr 2, r2
	intl 2
	fjmpzrl r0, bad
	loadhr buf2, r3
	fjmpnerll r3, 922746880, bad
	loadlr buf2, r0
	loadlr 0, r1
	intl 1
	loadhr ninval, r3
	fjmpnerll r3, 3, bad
	printl "ok!\n"

	; T8: timers are not interrupts: 11 is denied now, but the timer
	; started earlier still fires, in user mode
	printl "T8: "
	pushl on_tick
	pushl 2
	pushl 20
	intl 11				; denied: faults, the arguments stay put
	popr r1
	popr r1
	popr r1
	loadhr ninval, r3
	fjmpnerll r3, 4, bad
spin:
	loadhr tflag, r1
	fjmpzrl r1, spin
	loadhr tstatus, r1
	fjmpnerll r1, 0, bad
	printl "ok!\n"
	printl "PASS"
	printl "!!!\n"
	halt

on_tick:			; stack top: id, elapsed, return
	popr r20
	popr r21
	loadlh 1, tflag
	jmps

; fault handlers; stack top: fault code, then the faulting pc
on_inval:
	popr r4
	popr r5
	loadhr ninval, r6
	addlrr 1, r6, r6
	loadrh r6, ninval
	addlrr 2, r5, r5		; intl, intdis*, inten* are 2 words long
	pushr r5
	iret

on_mal:
	popr r4
	popr r5
	loadhr nmal, r6
	addlrr 1, r6, r6
	loadrh r6, nmal
	addlrr 2, r5, r5
	pushr r5
	iret

on_div:
	popr r4
	popr r5
	intenl 2
	loadlr 1, r6
	intenr r6
	intenl 9			; never denied: no effect
	intdisl 11
	addlrr 4, r5, r5		; divrrr is 4 words long
	pushr r5
	iret

bad:
	printl "FAIL"
	printl "!!!\n"
	halt

.data
idt:
idt_mal:	.word 0			; 0: malformed input
idt_heap:	.word 0			; 1: heap overrun
idt_div:	.word 0			; 2: divide by zero
idt_mod:	.word 0			; 3: modulo by zero
idt_inval:	.word 0			; 4: invalid interrupt
idt_spare:	.word x3 0		; 5-7: unused
ninval:		.word 0
nmal:		.word 0
tflag:		.word 0
tstatus:	.word 9
buf1:		.word x2 0
buf2:		.word x2 0
msg_ok:		.word "ok!\n"
