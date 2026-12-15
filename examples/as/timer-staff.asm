; timer-staff.asm - a timer started in staff mode fires into staff mode, even
; when the program has dropped to user mode since, and tret goes back to user
; mode. r62 (the IDT base) can only be named in staff mode, so reading it
; tells the two modes apart: in user mode it faults.
; PASS: prints "usertickuseruserdone"
heap 512
stack 300
entry start

start:
	loadlh on_reg, idt_reg
	loadlh on_mal, idt_mal
	loadlr idt, r62

	pushl 1234		; sentinel: stack must be balanced afterwards
	pushl on_timer		; started in staff mode
	pushl 7
	pushl 30
	intl 11
	popr r1
	fjmpnerll r1, 0, bad
	dropl user

user:
	; user mode cannot name r62; this faults and is skipped
	printl "user"
	loadrr r62, r2
	loadhr nreg, r1
	fjmpnerll r1, 1, bad

spin:				; no code of ours runs the handler; it just fires
	loadhr fired, r1
	fjmpnerll r1, 1, spin

	; back in user mode after tret: r62 faults again
	printl "user"
	loadrr r62, r2
	loadhr nreg, r1
	fjmpnerll r1, 2, bad

	; tret is staff mode only
	printl "user"
	tret			; faults (malformed input), skipped
	loadhr nmal, r1
	fjmpnerll r1, 1, bad

	popr r1
	fjmpnerll r1, 1234, bad
	printl "done"
	halt

on_timer:			; stack top: id, elapsed, return
	poph id
	poph elapsed
	loadrr r62, r3		; staff only: faults if we are still in user mode
	loadhr nreg, r5
	fjmpnerll r5, 1, bad	; staff mode only if the probe did not fault
	printl "tick"
	loadlh 1, fired
	tret

on_reg:				; stack top: fault code, then the faulting pc
	popr r4
	popr r5
	loadhr nreg, r6
	addlrr 1, r6, r6
	loadrh r6, nreg
	addlrr 3, r5, r5	; loadrr is 3 words long
	pushr r5
	iret

on_mal:
	popr r4
	popr r5
	loadhr nmal, r6
	addlrr 1, r6, r6
	loadrh r6, nmal
	addlrr 1, r5, r5	; tret is 1 word long
	pushr r5
	iret

bad:
	printl "FAIL"
	halt

.data
idt:
idt_mal:	.word 0		; 0: malformed input
idt_spare:	.word x4 0	; 1-4
idt_reg:	.word 0		; 5: invalid register
idt_spare2:	.word x2 0	; 6-7
nreg:		.word 0
nmal:		.word 0
fired:		.word 0
id:		.word 0
elapsed:	.word 0
