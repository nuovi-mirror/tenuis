; w0-w7	a window of words that nothing is stored in, to map things over
; p0-p7	10 11 12 ...	three sources to map the window onto
; q0-q7	20 21 22 ...
; s0-s7	30 31 32 ...
heap 4096
stack 2048
entry start
multi

start:
	loadlh on_fault, idt_heap
	loadlh on_fault, idt_perm
	loadlh on_fault, idt
	loadlr idt, r62

	pushl 1234			; sentinel: the stack must balance at the end

	; T1: map 4 words and read them through the window. unmapped words,
	; and the words that were mapped onto, still mean what they did
	printl "T1: "
	loadlr w0, r0
	loadlr p0, r1
	loadlr 4, r2
	memmaprrr r0, r1, r2
	loadhr w0, r3
	fjmpnerll r3, 10, bad
	loadhr w1, r3
	fjmpnerll r3, 11, bad
	loadhr w2, r3
	fjmpnerll r3, 12, bad
	loadhr w3, r3
	fjmpnerll r3, 13, bad
	loadhr w4, r3			; just past the window
	fjmpnerll r3, 0, bad
	loadhr p0, r3			; the target is still itself
	fjmpnerll r3, 10, bad
	printl "ok!\n"

	; T2: a store through the window lands in the target, and a store to the
	; target shows in the window. the window's own words are not touched
	printl "T2: "
	loadlh 99, w1
	loadhr p1, r3
	fjmpnerll r3, 99, bad
	loadlh 77, p2
	loadhr w2, r3
	fjmpnerll r3, 77, bad
	printl "ok!\n"

	; T3: mapping a range onto itself takes the mapping away. w1 reads its
	; own word again, which the store above never reached
	printl "T3: "
	loadlr w0, r0
	loadlr w0, r1
	loadlr 4, r2
	memmaprrr r0, r1, r2
	loadhr w1, r3
	fjmpnerll r3, 0, bad
	loadhr w2, r3
	fjmpnerll r3, 0, bad
	loadhr p1, r3
	fjmpnerll r3, 99, bad		; and that is where the store went
	loadlh 11, p1
	loadlh 12, p2
	printl "ok!\n"

	; T4: a new map over the middle of an old one splits it
	; w0 w1 w2 w3 -> p0 q0 q1 p3
	printl "T4: "
	loadlr w0, r0
	loadlr p0, r1
	loadlr 4, r2
	memmaprrr r0, r1, r2
	loadlr w1, r0
	loadlr q0, r1
	loadlr 2, r2
	memmaprrr r0, r1, r2
	loadhr w0, r3
	fjmpnerll r3, 10, bad
	loadhr w1, r3
	fjmpnerll r3, 20, bad
	loadhr w2, r3
	fjmpnerll r3, 21, bad
	loadhr w3, r3
	fjmpnerll r3, 13, bad
	printl "ok!\n"

	; T5: a map that cuts into two old ones, one from each side
	; w0 w1 -> p0 p1, w2 w3 -> q2 q3, then w1 w2 -> s0 s1
	printl "T5: "
	loadlr w0, r0
	loadlr w0, r1
	loadlr 4, r2
	memmaprrr r0, r1, r2		; clear
	loadlr p0, r1
	loadlr 2, r2
	memmaprrr r0, r1, r2
	loadlr w2, r0
	loadlr q2, r1
	memmaprrr r0, r1, r2
	loadlr w1, r0
	loadlr s0, r1
	memmaprrr r0, r1, r2
	loadhr w0, r3
	fjmpnerll r3, 10, bad
	loadhr w1, r3
	fjmpnerll r3, 30, bad
	loadhr w2, r3
	fjmpnerll r3, 31, bad
	loadhr w3, r3
	fjmpnerll r3, 23, bad
	printl "ok!\n"

	; T6: a double word whose two halves are not side by side in physical
	; memory. w0 w1 w2 w3 -> p0 q0 q1 p3, so the double word at w2 is q1:p3
	printl "T6: "
	loadlr w0, r0
	loadlr w0, r1
	loadlr 4, r2
	memmaprrr r0, r1, r2		; clear
	loadlr p0, r1
	memmaprrr r0, r1, r2
	loadlr w1, r0
	loadlr q0, r1
	loadlr 2, r2
	memmaprrr r0, r1, r2
	dwloadhd w2, d0
	dwloaddrr d0, r5, r6
	fjmpnerll r5, 21, bad
	fjmpnerll r6, 13, bad
	dwloadllh 5, 6, w0		; stores to w0 and w1: p0 and q0
	loadhr p0, r3
	fjmpnerll r3, 5, bad
	loadhr q0, r3
	fjmpnerll r3, 6, bad
	loadlh 10, p0
	loadlh 20, q0
	printl "ok!\n"

	; T7: code runs through the map. vstub is code that would print FAIL; it is
	; mapped onto rstub, which is what runs. rstub is 5 words, as vstub is
	printl "T7: "
	loadlr vstub, r0
	loadlr rstub, r1
	loadlr 5, r2
	memmaprrr r0, r1, r2
	loadlr 0, r9
	jmpl vstub
t7_done:
	fjmpnerll r9, 777, bad
	loadlr vstub, r0
	loadlr vstub, r1
	loadlr 5, r2
	memmaprrr r0, r1, r2		; and the mapping can be taken away again
	printl "ok!\n"

	; T8: a store of one byte, through the map
	printl "T8: "
	loadlr w0, r0
	loadlr w0, r1
	loadlr 4, r2
	memmaprrr r0, r1, r2		; clear
	loadlr p4, r1
	memmaprrr r0, r1, r2		; w0 w1 w2 w3 -> p4 p5 p6 p7
	loadlh 0, p4
	loadlr w0, r5
	mullrr 4, r5, r5		; word address -> byte address
	addlrr 1, r5, r5		; byte 1 of w0
	loadlr 171, r6
	bloadrfhir r6, r5
	loadhr p4, r3
	fjmpnerll r3, 11206656, bad	; 0x00AB0000: byte 1 of a big endian word
	loadlr 0, r7
	bloadfhirr r5, r7
	fjmpnerll r7, 171, bad
	printl "ok!\n"

	; T9: the copy and compare opcodes, through a map that is in two pieces
	; w0 w1 w2 w3 -> p0 q0 q1 p3
	printl "T9: "
	loadlr w0, r0
	loadlr w0, r1
	loadlr 4, r2
	memmaprrr r0, r1, r2		; clear
	loadlr p0, r1
	memmaprrr r0, r1, r2
	loadlr w1, r0
	loadlr q0, r1
	loadlr 2, r2
	memmaprrr r0, r1, r2
	loadlr w0, r10
	loadlr buf, r11
	loadlr 4, r12
	floopcopyfhirfhirr r10, r11, r12	; out of the window: p0 q0 q1 p3
	loadhr buf, r3
	fjmpnerll r3, 10, bad
	loadlr buf, r4
	addlrr 1, r4, r4
	loadfhirr r4, r3
	fjmpnerll r3, 20, bad
	addlrr 1, r4, r4
	loadfhirr r4, r3
	fjmpnerll r3, 21, bad
	addlrr 1, r4, r4
	loadfhirr r4, r3
	fjmpnerll r3, 13, bad
	loadlr src, r10
	loadlr w0, r11
	floopcopyfhirfhirr r10, r11, r12	; into the window: 1 2 3 4
	loadhr p0, r3
	fjmpnerll r3, 1, bad
	loadhr q0, r3
	fjmpnerll r3, 2, bad
	loadhr q1, r3
	fjmpnerll r3, 3, bad
	loadhr p3, r3
	fjmpnerll r3, 4, bad
	loadhr p1, r3			; words next to the pieces are left alone
	fjmpnerll r3, 11, bad
	loadlr w0, r10
	loadlr src, r11
	floopeqlfhirfhirrr r10, r11, r12, r13	; window against src: equal
	fjmpnerll r13, 1, bad
	loadlh 9, q1
	floopeqlfhirfhirrr r10, r11, r12, r13	; one word changed: not equal
	fjmpnerll r13, 0, bad
	loadlh 10, p0			; put back what the later tests expect
	loadlh 20, q0
	loadlh 21, q1
	loadlh 13, p3
	printl "ok!\n"

	; TA: save a map and get it back later. a saved map is a copy: restoring
	; it does not use it up, and changes made since do not reach it
	printl "TA: "
	loadlr w0, r0
	loadlr w0, r1
	loadlr 4, r2
	memmaprrr r0, r1, r2		; clear (r0 = w0 and r2 = 4 from here to the end of TA)
	loadlr p0, r1
	memmaprrr r0, r1, r2
	memmapsl 0			; map 0: the window is p
	loadlr q0, r1
	memmaprrr r0, r1, r2
	memmapsl 1			; map 1: the window is q
	memmaprl 0
	loadhr w0, r3
	fjmpnerll r3, 10, bad
	memmaprl 1
	loadhr w0, r3
	fjmpnerll r3, 20, bad
	memmaprl 0			; map 0 again
	loadhr w0, r3
	fjmpnerll r3, 10, bad
	loadlr s0, r1
	memmaprrr r0, r1, r2		; change the current map...
	loadhr w0, r3
	fjmpnerll r3, 30, bad
	memmaprl 0			; ...and map 0 is as it was saved
	loadhr w0, r3
	fjmpnerll r3, 10, bad
	loadlr s0, r1
	memmaprrr r0, r1, r2
	memmapsl 0			; saving over a map replaces it
	memmaprl 1
	memmaprl 0
	loadhr w0, r3
	fjmpnerll r3, 30, bad
	printl "ok!\n"

	; TB: the same with the id in a register, and a saved map with nothing in it
	printl "TB: "
	loadlr w0, r0
	loadlr w0, r1
	loadlr 4, r2
	memmaprrr r0, r1, r2		; clear
	memmapsl 2			; map 2: nothing mapped
	loadlr p0, r1
	memmaprrr r0, r1, r2
	loadhr w0, r3
	fjmpnerll r3, 10, bad
	loadlr 2, r8
	memmaprr r8			; back to nothing mapped: w0 is its own word
	loadhr w0, r3
	fjmpnerll r3, 0, bad
	loadlr q0, r1
	memmaprrr r0, r1, r2
	loadlr 5, r8
	memmapsr r8			; map 5: the window is q
	loadlr s0, r1
	memmaprrr r0, r1, r2
	memmaprr r8
	loadhr w0, r3
	fjmpnerll r3, 20, bad
	printl "ok!\n"

	; TC: operations that cannot be done fault, and leave the map alone
	printl "TC: "
	loadlr w0, r0
	loadlr p0, r1
	loadlr 4, r2
	memmaprrr r0, r1, r2		; a map to still have afterwards
	loadlh 0, faults
	loadlh tc1, resume
	memmaprl 9			; never saved
	printl "FAIL"
	printl "!!!\n"
	halt
tc1:
	loadhr lastcode, r3
	fjmpnerll r3, 0, bad
	loadlh tc2, resume
	memmapsl 16			; there are 16 maps, 0 - 15
	printl "FAIL"
	printl "!!!\n"
	halt
tc2:
	loadhr lastcode, r3
	fjmpnerll r3, 0, bad
	loadlr 4294967295, r8
	loadlh tc3, resume
	memmapsr r8
	printl "FAIL"
	printl "!!!\n"
	halt
tc3:
	loadhr lastcode, r3
	fjmpnerll r3, 0, bad
	loadlr w0, r0
	loadlr 4094, r1			; the heap is 4096 words: 4 words from 4094 is two too many
	loadlr 4, r2
	loadlh tc4, resume
	memmaprrr r0, r1, r2
	printl "FAIL"
	printl "!!!\n"
	halt
tc4:
	loadhr lastcode, r3
	fjmpnerll r3, 1, bad
	loadlr 4294967280, r0		; 32 words from here run off the end of the address space
	loadlr p0, r1
	loadlr 32, r2
	loadlh tc5, resume
	memmaprrr r0, r1, r2
	printl "FAIL"
	printl "!!!\n"
	halt
tc5:
	loadhr lastcode, r3
	fjmpnerll r3, 1, bad
	loadhr faults, r3
	fjmpnerll r3, 5, bad
	loadhr w0, r3			; the map from before is still there
	fjmpnerll r3, 10, bad
	loadhr w3, r3
	fjmpnerll r3, 13, bad
	printl "ok!\n"

	; TD: permissions belong to the words behind the map, and a range given to
	; memmodrrr is a virtual one. w0 w1 w2 w3 -> p0 q0 q1 p3, all made read-only
	printl "TD: "
	loadlr w1, r0
	loadlr q0, r1
	loadlr 2, r2
	memmaprrr r0, r1, r2
	loadlr w0, r0
	loadlr 4, r1
	loadlr 1, r2			; perm: R
	memmodrrr r0, r1, r2
	loadlh td1, resume
	loadlh 5, p0			; the word itself
	printl "FAIL"
	printl "!!!\n"
	halt
td1:
	loadhr lastcode, r3
	fjmpnerll r3, 7, bad
	loadlh td2, resume
	loadlh 5, q1			; one from the middle, which a window word reaches
	printl "FAIL"
	printl "!!!\n"
	halt
td2:
	loadhr lastcode, r3
	fjmpnerll r3, 7, bad
	loadlh td3, resume
	loadlh 5, w1			; and through the window
	printl "FAIL"
	printl "!!!\n"
	halt
td3:
	loadhr lastcode, r3
	fjmpnerll r3, 7, bad
	loadlh 5, p1			; p1 is not behind the window: still writable
	loadlr w0, r0
	loadlr 4, r1
	loadlr 3, r2			; perm: R | W again
	memmodrrr r0, r1, r2
	loadlh 5, p0
	loadlh 5, q1
	printl "ok!\n"

	; TE: virtual addresses are not limited by the size of the heap
	printl "TE: "
	loadlr 268435456, r0		; 0x10000000
	loadlr p0, r1
	loadlr 2, r2
	memmaprrr r0, r1, r2
	loadlr 55, r5
	loadrfhir r5, r0
	loadhr p0, r3
	fjmpnerll r3, 55, bad
	loadlr 268435457, r6
	loadfhirr r6, r7		; p1: 5, from TD
	fjmpnerll r7, 5, bad
	loadlr 268435458, r6		; one past the mapping: not mapped, not in the heap
	loadlh te1, resume
	loadfhirr r6, r7
	printl "FAIL"
	printl "!!!\n"
	halt
te1:
	loadhr lastcode, r3
	fjmpnerll r3, 1, bad
	loadlr 268435456, r0
	loadlr 268435456, r1
	loadlr 2, r2
	memmaprrr r0, r1, r2		; unmapped, though that is not a place in the heap
	loadlh te2, resume
	loadfhirr r0, r7
	printl "FAIL"
	printl "!!!\n"
	halt
te2:
	loadhr lastcode, r3
	fjmpnerll r3, 1, bad
	loadlh 10, p0
	loadlh 11, p1
	printl "ok!\n"

	; TF: the stack in a mapped place, and a fault taken while it is there.
	; the fault frame is written, and read back by the handler, at the
	; virtual stack pointer
	printl "TF: "
	loadlr 536870912, r0		; 0x20000000
	loadlr stk0, r1
	loadlr 16, r2
	memmaprrr r0, r1, r2
	loadrr r63, r20			; the real stack pointer, for later
	loadlr 536870912, r63
	pushl 4321
	loadhr stk1, r3
	fjmpnerll r3, 4321, bad		; it went through the map
	popr r9
	fjmpnerll r9, 4321, bad
	loadlr 805306368, r6		; 0x30000000
	loadlh tf1, resume
	loadfhirr r6, r7		; unmapped and outside the heap: a fault, with sp out there
	printl "FAIL"
	printl "!!!\n"
	halt
tf1:
	loadhr stk2, r3			; the handler's frame was at the virtual stack pointer
	fjmpnerll r3, 1, bad		; the second word of a frame is the fault code
	loadrr r63, r4
	fjmpnerll r4, 536870912, bad	; and the handler popped it all
	loadrr r20, r63
	loadlr 536870912, r0
	loadlr 536870912, r1
	loadlr 16, r2
	memmaprrr r0, r1, r2
	printl "ok!\n"

	; TG: a thread starts with a copy of the maps of the thread that started it.
	; the child must see the map as it was at spawnll, though the parent changes it
	; straight away, and a change the child makes is not seen by the parent
	printl "TG: "
	loadlr w0, r0
	loadlr p0, r1
	loadlr 4, r2
	memmaprrr r0, r1, r2
	loadlh 0, child_done
	spawnll cstk, child
	loadlr q0, r1
	memmaprrr r0, r1, r2		; the parent's window is q now
tg_wait:
	loadhr child_done, r3
	fjmpnerll r3, 1, tg_wait
	loadhr res1, r3
	fjmpnerll r3, 10, bad		; the child saw p
	loadhr res2, r3
	fjmpnerll r3, 30, bad		; and its own change
	loadhr w0, r3
	fjmpnerll r3, 20, bad		; the parent still has q
	printl "ok!\n"

	; TH: user mode cannot change the map. a map decides what every address
	; means, the IDT's among them, so letting it would be a way into staff mode
	printl "TH: "
	loadlr w0, r0
	loadlr p0, r1
	loadlr 4, r2
	memmaprrr r0, r1, r2		; the map user mode will find
	memmapsl 3
	loadlh 0, faults
	dropl th_user
th_user:
	loadlr w0, r0
	loadlr q0, r1
	loadlr 4, r2
	loadlh th1, resume
	memmaprrr r0, r1, r2
	printl "FAIL"
	printl "!!!\n"
	halt
th1:
	loadlh th2, resume
	memmapsl 4
	printl "FAIL"
	printl "!!!\n"
	halt
th2:
	loadlr 4, r8
	loadlh th3, resume
	memmapsr r8
	printl "FAIL"
	printl "!!!\n"
	halt
th3:
	loadlh th4, resume
	memmaprl 3
	printl "FAIL"
	printl "!!!\n"
	halt
th4:
	loadlr 3, r8
	loadlh th5, resume
	memmaprr r8
	printl "FAIL"
	printl "!!!\n"
	halt
th5:
	loadhr faults, r3
	fjmpnerll r3, 5, bad		; five attempts, five faults
	loadhr lastcode, r3
	fjmpnerll r3, 0, bad
	loadhr w0, r3
	fjmpnerll r3, 10, bad		; and the map is the one that was there
	printl "ok!\n"

	printl "PASS"
	printl "ED!\n"
	popr r9
	fjmpnerll r9, 1234, bad
	halt

; the thread of TG. it reads the window, changes its own map, reads again
child:
	loadhr w0, r3
	loadrh r3, res1
	loadlr w0, r0
	loadlr s0, r1
	loadlr 4, r2
	memmaprrr r0, r1, r2
	loadhr w0, r3
	loadrh r3, res2
	loadlh 1, child_done
	stop

; fault handler: stack top is the fault code, then the faulting pc.
; uses only r54-r59, as the fault handler convention requires.
on_fault:
	popr r54			; fault code
	popr r55			; faulting pc
	loadrh r54, lastcode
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

; vstub is only ever run through the map, which sends it to rstub. if the
; map does not work it prints FAIL. both are 5 words long
vstub:
	printl "FAIL"
	printl "!!!\n"
	halt
rstub:
	loadlr 777, r9
	jmpl t7_done

.data
idt:		.word 0			; 0: bad operand, as a map id that cannot be used
idt_heap:	.word 0			; 1: heap overrun
idt_spare:	.word x5 0		; 2-6: unused
idt_perm:	.word 0			; 7: memory permission violation
faults:		.word 0			; number of faults handled
lastcode:	.word 0			; code of the most recent one
resume:		.word 0			; where the handler returns to

w0:	.word 0
w1:	.word 0
w2:	.word 0
w3:	.word 0
w4:	.word 0
w5:	.word 0
w6:	.word 0
w7:	.word 0
p0:	.word 10
p1:	.word 11
p2:	.word 12
p3:	.word 13
p4:	.word 14
p5:	.word 15
p6:	.word 16
p7:	.word 17
q0:	.word 20
q1:	.word 21
q2:	.word 22
q3:	.word 23
q4:	.word 24
q5:	.word 25
q6:	.word 26
q7:	.word 27
s0:	.word 30
s1:	.word 31
s2:	.word 32
s3:	.word 33
s4:	.word 34
s5:	.word 35
s6:	.word 36
s7:	.word 37
src:	.word 1
	.word 2
	.word 3
	.word 4
buf:	.word x8 0
stk0:	.word 0				; the stack of TF, 16 words, which the map moves
stk1:	.word 0
stk2:	.word 0
	.word x13 0
child_done:	.word 0			; TG
res1:		.word 0
res2:		.word 0
cstk:		.word x16 0		; the child's stack
