; staffmode.asm - tests for staff mode and user mode
heap 2048
stack 1536
entry start

start:
	; every fault goes to on_fault
	loadlh on_fault, idt0
	loadlh on_fault, idt1
	loadlh on_fault, idt2
	loadlh on_fault, idt3
	loadlh on_fault, idt4
	loadlh on_fault, idt5
	loadlh on_fault, idt6
	loadlh on_fault, idt7
	loadlr idt0, r62

	; staff memory: kernel code is [0, ucode) as R|X|S (13),
	; kernel data is [idt0, ucell) as R|W|S (11)
	loadlr 0, r1
	loadlr ucode, r2
	loadlr 13, r3
	memmodrrr r1, r2, r3

	loadlr idt0, r1
	loadlr ucell, r2
	subrrr r2, r1, r2
	loadlr 11, r3
	memmodrrr r1, r2, r3

	loadlh 11, kcell

	; S1: a fault taken in staff mode returns to staff mode on iret
	printl "S1: "
	loadlh 2, exp_code
	loadlh s1_fault, exp_pc
	loadlh s1_after, resume
	loadlh 0, exp_end
	loadlr 0, r1
	loadrh r1, hits
	loadlr 10, r4
	loadlr 0, r5
	loadlr 7, r6
s1_fault:
	divrrr r4, r5, r6		; fault 2
s1_after:
	loadlh 5, kcell			; staff memory write: faults if iret dropped us
	loadlh 11, kcell
	loadhr hits, r1
	fjmpnerll r1, 1, bad
	printl "ok!\n"

	; U1: user mode cannot write r62
	printl "U1: "
	loadlh 5, exp_code
	loadlh u1, exp_pc
	loadlh u1_end, resume
	loadlh u1_end, exp_end
	loadlh k_u1, knext
	loadlr 0, r1
	loadrh r1, hits
	dropl u1
k_u1:
	loadhr hits, r1
	fjmpnerll r1, 1, bad
	printl "ok!\n"

	; U2: user mode cannot write r63
	printl "U2: "
	loadlh 5, exp_code
	loadlh u2, exp_pc
	loadlh u2_end, resume
	loadlh u2_end, exp_end
	loadlh k_u2, knext
	loadlr 0, r1
	loadrh r1, hits
	dropl u2
k_u2:
	loadhr hits, r1
	fjmpnerll r1, 1, bad
	printl "ok!\n"

	; U3: user mode cannot read r63
	printl "U3: "
	loadlh 5, exp_code
	loadlh u3, exp_pc
	loadlh u3_end, resume
	loadlh u3_end, exp_end
	loadlh k_u3, knext
	loadlr 0, r1
	loadrh r1, hits
	dropl u3
k_u3:
	loadhr hits, r1
	fjmpnerll r1, 1, bad
	printl "ok!\n"

	; U4: push and pop still work in user mode (no fault expected)
	printl "U4: "
	loadlh 65535, exp_code
	loadlh 0, exp_pc
	loadlh 0, resume
	loadlh u4_end, exp_end
	loadlh k_u4, knext
	loadlr 0, r1
	loadrh r1, hits
	dropl u4
k_u4:
	loadhr hits, r1
	fjmpnerll r1, 0, bad
	printl "ok!\n"

	; U5: user mode cannot read staff data
	printl "U5: "
	loadlh 7, exp_code
	loadlh u5, exp_pc
	loadlh u5_end, resume
	loadlh u5_end, exp_end
	loadlh k_u5, knext
	loadlr 0, r1
	loadrh r1, hits
	dropl u5
k_u5:
	loadhr hits, r1
	fjmpnerll r1, 1, bad
	printl "ok!\n"

	; U6: user mode cannot write staff data, and the word is unchanged
	printl "U6: "
	loadlh 7, exp_code
	loadlh u6, exp_pc
	loadlh u6_end, resume
	loadlh u6_end, exp_end
	loadlh k_u6, knext
	loadlr 0, r1
	loadrh r1, hits
	dropl u6
k_u6:
	loadhr hits, r1
	fjmpnerll r1, 1, bad
	loadhr kcell, r1
	fjmpnerll r1, 11, bad
	printl "ok!\n"

	; U7: user mode cannot jump into staff code
	printl "U7: "
	loadlh 7, exp_code
	loadlh kfunc, exp_pc
	loadlh u7_end, resume
	loadlh u7_end, exp_end
	loadlh k_u7, knext
	loadlr 0, r1
	loadrh r1, hits
	dropl u7
k_u7:
	loadhr hits, r1
	fjmpnerll r1, 1, bad
	printl "ok!\n"

	; U8: user mode may remove a permission, but not add it back
	printl "U8: "
	loadlh 7, exp_code
	loadlh u8_fault, exp_pc
	loadlh u8_end, resume
	loadlh u8_end, exp_end
	loadlh k_u8, knext
	loadlr 0, r1
	loadrh r1, hits
	dropl u8
k_u8:
	loadhr hits, r1
	fjmpnerll r1, 1, bad
	printl "ok!\n"

	; U9: the write permission U8 removed is really gone
	printl "U9: "
	loadlh 7, exp_code
	loadlh u9, exp_pc
	loadlh u9_end, resume
	loadlh u9_end, exp_end
	loadlh k_u9, knext
	loadlr 0, r1
	loadrh r1, hits
	dropl u9
k_u9:
	loadhr hits, r1
	fjmpnerll r1, 1, bad
	printl "ok!\n"

	; U10: user mode cannot mark its own memory as staff memory
	printl "U10:"
	loadlh 7, exp_code
	loadlh u10_fault, exp_pc
	loadlh u10_resume, resume
	loadlh u10_end, exp_end
	loadlh k_u10, knext
	loadlr 0, r1
	loadrh r1, hits
	dropl u10
k_u10:
	loadhr hits, r1
	fjmpnerll r1, 1, bad
	printl "ok!\n"

	; U11: user mode cannot memmod staff memory, even to remove permissions
	printl "U11:"
	loadlh 7, exp_code
	loadlh u11_fault, exp_pc
	loadlh u11_end, resume
	loadlh u11_end, exp_end
	loadlh k_u11, knext
	loadlr 0, r1
	loadrh r1, hits
	dropl u11
k_u11:
	loadhr hits, r1
	fjmpnerll r1, 1, bad
	loadlh 5, kcell			; still R|W: this would fault if it was removed
	loadhr kcell, r1
	fjmpnerll r1, 5, bad
	printl "ok!\n"

	; U12: iret is not available in user mode
	printl "U12:"
	loadlh 0, exp_code
	loadlh u12, exp_pc
	loadlh u12_end, resume
	loadlh u12_end, exp_end
	loadlh k_u12, knext
	loadlr 0, r1
	loadrh r1, hits
	dropl u12
k_u12:
	loadhr hits, r1
	fjmpnerll r1, 1, bad
	printl "ok!\n"

	printl "PASS"
	printl "ED!\n"
	halt

; fault handler, runs in staff mode. stack top is the fault code, then pc.
on_fault:
	popr r54			; fault code
	popr r55			; faulting pc

	; the end of a user program: a staff memory read at exp_end
	loadhr exp_end, r56
	fjmpnerrl r55, r56, expected
	fjmpnerll r54, 7, expected
	loadhr knext, r57
	jmpr r57			; back to the kernel

expected:
	loadhr exp_code, r56
	fjmpnerrl r54, r56, bad
	loadhr exp_pc, r56
	fjmpnerrl r55, r56, bad
	loadhr hits, r56
	addlrr 1, r56, r56
	loadrh r56, hits
	loadhr resume, r57
	pushr r57
	iret				; back to the mode that faulted

bad:
	printl "FAIL"
	printl "!!!\n"
	halt

; staff code that user mode must not be able to enter. the first
; instruction has no operands on purpose: only the fetch check can stop it,
; an operand read would not. if it runs, the VM stops with no PASSED!
kfunc:
	halt

; ---- user mode programs. each starts with the instruction that must fault
ucode:
u1:
	loadlr 0, r62
u1_end:
	loadhr kcell, r4
	jmpl ubad

u2:
	loadlr 0, r63
u2_end:
	loadhr kcell, r4
	jmpl ubad

u3:
	loadrr r63, r4
u3_end:
	loadhr kcell, r4
	jmpl ubad

u4:
	pushl 77
	popr r4
	fjmpnerll r4, 77, ubad
u4_end:
	loadhr kcell, r4
	jmpl ubad

u5:
	loadhr kcell, r4
u5_end:
	loadhr kcell, r4
	jmpl ubad

u6:
	loadlh 99, kcell
u6_end:
	loadhr kcell, r4
	jmpl ubad

u7:
	jmpl kfunc
u7_end:
	loadhr kcell, r4
	jmpl ubad

u8:
	loadlr ucell, r1
	loadlr 1, r2
	loadlr 1, r3			; R only: taking W away is allowed
	memmodrrr r1, r2, r3
	loadlr 3, r3			; R|W
u8_fault:
	memmodrrr r1, r2, r3		; putting it back is not
u8_end:
	loadhr kcell, r4
	jmpl ubad

u9:
	loadlh 99, ucell
u9_end:
	loadhr kcell, r4
	jmpl ubad

u10:
	loadlr ucell2, r1
	loadlr 1, r2
	loadlr 11, r3			; R|W|S
u10_fault:
	memmodrrr r1, r2, r3
u10_resume:
	loadhr ucell2, r4		; must still be readable by user mode
u10_end:
	loadhr kcell, r4
	jmpl ubad

u11:
	loadlr kcell, r1
	loadlr 1, r2
	loadlr 0, r3			; removing everything is still a touch
u11_fault:
	memmodrrr r1, r2, r3
u11_end:
	loadhr kcell, r4
	jmpl ubad

u12:
	iret
u12_end:
	loadhr kcell, r4
	jmpl ubad

; reached only if a user program got somewhere it should not have
ubad:
	printl "FAIL"
	printl "!!!\n"
	halt

.data
; ---- kernel data: staff memory
idt0:		.word 0
idt1:		.word 0
idt2:		.word 0
idt3:		.word 0
idt4:		.word 0
idt5:		.word 0
idt6:		.word 0
idt7:		.word 0
hits:		.word 0			; expected faults seen by the current test
exp_code:	.word 0			; the fault code the test expects
exp_pc:		.word 0			; and the pc it expects it at
exp_end:	.word 0			; pc of the staff read that ends a user program
resume:		.word 0			; where the handler sends the user program
knext:		.word 0			; where the kernel carries on after a test
kcell:		.word 0

; ---- user data: ordinary memory
ucell:		.word 0
ucell2:		.word 0
