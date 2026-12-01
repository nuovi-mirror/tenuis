; double fault

heap 256
stack 128
entry start

start:
	loadlh on_div, idt_div
	loadlr idt, r62
	printl "go: "
	loadlr 0, r2
	divrrr r2, r2, r3		; faults -> on_div
	printl "BAD!"
	halt

on_div:
	divrrr r2, r2, r3		; faults again while in the handler
	printl "BAD!"
	halt

.data
idt:		.word 0
idt_heap:	.word 0
idt_div:	.word 0
idt_spare:	.word x5 0
