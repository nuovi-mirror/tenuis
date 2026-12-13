; a small demo using the kernel listed; must be compiled against it
; task A spins until task B sets the flag. Without preemption it never ends.
task_a:
a_wait:
	loadhr flag, r1
	fjmpzrl r1, a_wait
	loadlr 1, r0			; write
	mulllr msg_a, 4, r1
	loadlr 47, r2
	intl 255
	loadlr 0, r0			; exit
	intl 255

task_b:
	loadlh 1, flag
	loadlr 1, r0
	mulllr msg_b, 4, r1
	loadlr 30, r2
	intl 255
	loadlr 0, r0
	intl 255

; task table; one jump per task to run
user_entries:
	jmpl task_a
	jmpl task_b

.data
user_ntasks: .word 2
flag: .word 0
msg_a: .word "task"
	.word " A: "
	.word "B ra"
	.word "n wh"
	.word "ile "
	.word "I sp"
	.word "un, "
	.word "so I"
	.word " was"
	.word " pre"
	.word "empt"
	.word "ed\n\0"
msg_b: .word "task"
	.word " B: "
	.word "runn"
	.word "ing "
	.word "whil"
	.word "e A "
	.word "spin"
	.word "s\n\0\0"
