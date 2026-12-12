; staffmode-frame.asm - a fault from user mode must not write its frame
; into staff memory, even if the user stack pointer points there.

; PASS: output ends in "Double fault: Fault 5", and the exit status is 5.
; FAIL: the handler runs and prints FAIL (the frame was written).

heap 1024
stack 512
entry start

start:
	loadlh on_fault, idt0
	loadlh on_fault, idt5
	loadlr idt0, r62

	; kernel data [idt0, ucell) is staff memory, R|W|S
	loadlr idt0, r1
	loadlr ucell, r2
	subrrr r2, r1, r2
	loadlr 11, r3
	memmodrrr r1, r2, r3

	printl "F1: "
	loadlr idt0, r63		; sp+1 is now staff memory
	dropl user

user:
	loadlr 0, r62			; fault 5, frame goes to sp+1
	halt

on_fault:
	printl "FAIL"
	printl "!!!\n"
	halt

.data
idt0:		.word 0
idt1:		.word 0
idt2:		.word 0
idt3:		.word 0
idt4:		.word 0
idt5:		.word 0
ucell:		.word 0
