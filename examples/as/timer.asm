; timer.asm - start a 30 ms timer and spin until its handler has run
; PASS: prints "tickdone"
heap 256
stack 128
entry start

start:
	pushl 1234		; sentinel: stack must be balanced afterwards
	pushl on_timer		; handler
	pushl 7			; id
	pushl 30		; milliseconds
	intl 11
	popr r1			; status
	fjmpnerll r1, 0, bad

spin:
	loadhr fired, r1
	fjmpnerll r1, 1, spin

	popr r1
	fjmpnerll r1, 1234, bad
	printl "done"
	halt

on_timer:			; stack top: id, elapsed, return
	poph id
	poph elapsed
	loadlh 1, fired
	printl "tick"
	jmps

bad:
	printl "FAIL"
	halt

.data
fired:		.word 0
id:		.word 0
elapsed:	.word 0
