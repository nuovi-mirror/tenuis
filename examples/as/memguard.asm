heap 1024
stack 512
entry start

start:
	; install the fault 7 handler, then point r62 at the table
	loadlh on_fault, idt_perm
	loadlr idt, r62

	pushl 1234			; sentinel: stack must be balanced at the end

	; T1: data is read/write by default
	printl "T1: "
	loadlh 11, cell
	loadhr cell, r1
	fjmpnerll r1, 11, bad
	loadhr faults, r1
	fjmpnerll r1, 0, bad
	printl "ok!\n"

	; T2: a write to a read-only word faults, and the word is unchanged
	printl "T2: "
	loadlr cell, r1			; start address
	loadlr 1, r2			; count
	loadlr 1, r3			; perm: R
	memmodrrr r1, r2, r3
	loadlh t2_resume, resume
	loadlh 99, cell			; must fault
	printl "FAIL"
	printl "!!!\n"
	halt
t2_resume:
	loadhr cell, r4			; reads are still allowed
	fjmpnerll r4, 11, bad
	loadhr faults, r1
	fjmpnerll r1, 1, bad
	printl "ok!\n"

	; T3: restoring write permission makes the same write succeed
	printl "T3: "
	loadlr cell, r1
	loadlr 1, r2
	loadlr 3, r3			; perm: R | W
	memmodrrr r1, r2, r3
	loadlh 99, cell
	loadhr cell, r4
	fjmpnerll r4, 99, bad
	printl "ok!\n"

	; T4: the code region is not writable
	printl "T4: "
	loadhr 0, r6			; word 0 is code; reading is fine
	loadlh t4_resume, resume
	loadlh 0, 0			; must fault
	printl "FAIL"
	printl "!!!\n"
	halt
t4_resume:
	loadhr 0, r7
	fjmpnerrl r6, r7, bad
	loadhr faults, r1
	fjmpnerll r1, 2, bad
	printl "ok!\n"

	; T5: a byte store into a read-only word faults too
	printl "T5: "
	loadlr cell, r1
	loadlr 1, r2
	loadlr 1, r3			; R only
	memmodrrr r1, r2, r3
	loadlr cell, r5
	mullrr 4, r5, r5		; word address -> byte address
	loadlr 255, r6
	loadlh t5_resume, resume
	bloadrfhir r6, r5		; must fault
	printl "FAIL"
	printl "!!!\n"
	halt
t5_resume:
	loadhr cell, r4
	fjmpnerll r4, 99, bad
	loadhr faults, r1
	fjmpnerll r1, 3, bad
	printl "ok!\n"

	; T6: a range check sees one read-only word in the middle of a range.
	; buf is 8 words; make only buf[5] read-only, then copy 8 words in.
	; The copy must fault before writing anything (buf[0] stays 0).
	printl "T6: "
	loadlr buf, r1
	addlrr 5, r1, r8		; r8 = &buf[5]
	loadlr 1, r2
	loadlr 1, r3			; R only
	memmodrrr r8, r2, r3
	loadlr src, r10
	loadlr buf, r11
	loadlr 8, r12
	loadlh t6_resume, resume
	floopcopyfhirfhirr r10, r11, r12	; must fault
	printl "FAIL"
	printl "!!!\n"
	halt
t6_resume:
	loadhr buf, r4
	fjmpnerll r4, 0, bad		; no partial copy
	loadhr faults, r1
	fjmpnerll r1, 4, bad
	printl "ok!\n"

	; T7: take X away from one code word, then jump to it.
	; The fault pc must be that word's address.
	printl "T7: "
	loadlr victim, r1
	loadlr 1, r2
	loadlr 1, r3			; R only, no X
	memmodrrr r1, r2, r3
	loadlh t7_resume, resume
	jmpl victim			; must fault at fetch
t7_resume:
	loadhr faults, r1
	fjmpnerll r1, 5, bad
	loadhr lastpc, r1
	fjmpnerll r1, victim, bad
	printl "ok!\n"

	; T8: permission bits outside R|W|X|S are rejected
	printl "T8: "
	loadlr cell, r1
	loadlr 1, r2
	loadlr 16, r3			; bit 8 is the staff bit now; 16 is invalid
	loadlh t8_resume, resume
	memmodrrr r1, r2, r3		; must fault
	printl "FAIL"
	printl "!!!\n"
	halt
t8_resume:
	loadhr faults, r1
	fjmpnerll r1, 6, bad
	printl "ok!\n"

	; T9: the stack came back exactly as we left it
	printl "T9: "
	popr r9
	fjmpnerll r9, 1234, bad
	printl "ok!\n"

	printl "PASS"
	printl "ED!\n"
	halt

; fault handler: stack top is the fault code, then the faulting pc.
; uses only r54-r59, as the fault handler convention requires.
on_fault:
	popr r54			; fault code
	popr r55			; faulting pc
	fjmpnerll r54, 7, bad		; only memory permission faults expected
	loadrh r55, lastpc
	loadhr faults, r56
	addlrr 1, r56, r56
	loadrh r56, faults
	loadhr resume, r57
	pushr r57
	iret

bad:
	printl "FAIL"
	printl "!!!\n"
	halt

; victim is placed after every halt, so it only runs if X is wrongly
; still set on it.
victim:
	printl "FAIL"
	printl "!!!\n"
	halt

.data
idt:		.word 0			; 0: bad opcode   (no handler)
idt_heap:	.word 0			; 1: heap overrun
idt_div:	.word 0			; 2: divide by zero
idt_spare:	.word x4 0		; 3-6: unused
idt_perm:	.word 0			; 7: memory permission violation
faults:		.word 0			; number of faults handled
lastpc:		.word 0			; pc of the most recent fault
resume:		.word 0			; where the handler returns to
cell:		.word 0
src:		.word 1
		.word 2
		.word 3
		.word 4
		.word 5
		.word 6
		.word 7
		.word 8
buf:		.word x8 0
