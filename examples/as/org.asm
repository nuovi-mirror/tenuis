entry start
heap 4096

start:
	loadhr val, r0
	printr r0
	jmpl finish

; the next instruction is placed at address 1000
.org 1000
finish:
	halt

.data
; absolute address, past the end of the code
.org 2000
val: .word "hi!\n"

; relative forms: +n skips forward, -n moves back and overwrites
patched: .word 1
	.org -1
	.word 2		; patched is now 2
	.org +3		; three zero words
tail: .word 9
