heap 256
stack 128
entry start

start:
	; install the handlers, then point r62 at the table
	loadlh on_heap, idt_heap
	loadlh on_div, idt_div
	loadlr idt, r62

	pushl 1234			; sentinel: stack must be balanced afterwards

	; T1: divide by zero is caught and skipped
	printl "T1: "
	loadlr 10, r1
	loadlr 0, r2
	loadlr 77, r3
	divrrr r1, r2, r3		; faults; r3 must stay untouched
	fjmpnerll r3, 77, bad
	printl "ok!\n"

	; T2: a different fault code reaches a different handler
	printl "T2: "
	loadlh 7, 9999			; heap address out of range
	printl "ok!\n"

	; T3: a second fault works, so iret really left fault mode
	printl "T3: "
	divrrr r1, r2, r3
	printl "ok!\n"

	; T4: the stack came back exactly as it was
	printl "T4: "
	popr r9
	fjmpnerll r9, 1234, bad
	printl "ok!\n"

	; T5: with no table installed we get the old fatal dump (exit code 2)
	printl "T5: "
	loadlr 0, r62
	divrrr r1, r2, r3
	printl "BAD!"			; never reached
	halt

on_div:					; stack top: code, then faulting pc
	popr r4
	popr r5
	fjmpnerll r4, 2, bad		; right code?
	printl "div "
	addlrr 4, r5, r5		; divrrr is 4 words long
	pushr r5
	iret

on_heap:
	popr r4
	popr r5
	fjmpnerll r4, 1, bad
	printl "mem "
	addlrr 3, r5, r5		; loadlh is 3 words long
	pushr r5
	iret

bad:
	printl "FAIL"
	printl "!!!\n"
	halt

.data
idt:		.word 0			; 0: bad opcode   (no handler)
idt_heap:	.word 0			; 1: heap overrun
idt_div:	.word 0			; 2: divide by zero
idt_spare:	.word x5 0		; 3-7: unused
