; intdisable-threads.asm - an interrupt disabled by one thread is denied to
; user mode in the others, even for a thread that was already running
; PASS: prints ok!
multi
heap 1024
entry start

start:
	loadlh on_inval, idt_inval
	loadlr idt, r62
	spawnll stk, worker

wait_ready:				; the worker is in user mode, spinning
	loadhr ready, r1
	fjmpzrl r1, wait_ready

	printl "T9: "
	intdisl 2			; deny it only now, after the worker started
	loadlh 1, go

wait_done:
	loadhr done, r1
	fjmpzrl r1, wait_done

	loadhr ninval, r1
	fjmpnerll r1, 1, bad
	loadhr buf, r1
	fjmpnerll r1, 0, bad		; the interrupt never ran
	printl "ok!\n"
	halt

worker:
	dropl wuser
wuser:
	loadlh 1, ready
wspin:
	loadhr go, r1
	fjmpzrl r1, wspin
	loadlr 7, r0
	loadlr buf, r1
	loadlr 2, r2
	intl 2				; must fault in this thread
	loadlh 1, done
	stop

on_inval:				; stack top: code, then the faulting pc
	popr r4
	popr r5
	loadhr ninval, r6
	addlrr 1, r6, r6
	loadrh r6, ninval
	addlrr 2, r5, r5		; intl is 2 words long
	pushr r5
	iret

bad:
	printl "FAIL"
	printl "!!!\n"
	halt

.data
idt:
idt_mal:	.word 0
idt_heap:	.word 0
idt_div:	.word 0
idt_mod:	.word 0
idt_inval:	.word 0			; 4: invalid interrupt
idt_spare:	.word x3 0
ninval:		.word 0
ready:		.word 0
go:		.word 0
done:		.word 0
buf:		.word x2 0
stk:		.word x64 0
