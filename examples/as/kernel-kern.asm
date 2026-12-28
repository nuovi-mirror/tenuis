				; a small, general-purpose kernel
				; for the Tenuis processor; very
				; basic thing, just a demo

entry _start

				; user-mode stubs
tramp:
	pushl tick_stub
	pushl 1
	pushl 20
	intl 11
	poph tramp_status
	pushr r0			; r0 is the task's; save it
	loadlr 4, r0			; syscall 4: timer armed, close int 11
	intl 255
	popr r0
	pushh resume_pc
	jmps

tick_stub:			; stack, top first
				; id, elapsed, interrupted pc
	pushr r0
	loadlr 3, r0
tick_trap:
	intl 255

				; kernel code
kcode_start:
_start:
				; set up the IDT
	loadlr idt_0, r62
	loadlh fh_0, idt_0
	loadlh fh_1, idt_1
	loadlh fh_2, idt_2
	loadlh fh_3, idt_3
	loadlh fh_4, idt_4
	loadlh fh_5, idt_5
	loadlh fh_6, idt_6
	loadlh fh_7, idt_7

				; disable interrupts for user mode
	loadlr 254, r0
k_dintl:
	intdisr r0		; disable the interrupt
	floopnzrl r0, k_dintl	; loop
	

				; sanity: user code/data must sit before 
				; the kernel's, proving the kernel was
				; linked after the program
	loadlr user_entries, r4
	loadlr kcode_start, r5
	ucmprrr r5, r4, r6
	jmpgerl r6, order_ok1
	jmpl order_bad
order_ok1:
	loadlr user_ntasks, r4
	loadlr kdata_start, r5
	ucmprrr r5, r4, r6
	jmpgerl r6, order_ok2
order_bad:
	loadlr m_order, r2
	loadlr 53, r3
	loadlr kp_0, r58
	jmpl kputs
kp_0:
	halt
order_ok2:

	loadlr kcode_start, r0
	subllr kcode_end, kcode_start, r1
	loadlr 13, r2
	memmodrrr r0, r1, r2		; kernel code: read+exec+staff
	loadlr kdata_start, r0
	subllr kdata_end, kdata_start, r1
	loadlr 11, r2
	memmodrrr r0, r1, r2		; kernel data: read+write+staff

					; read the task list the user 
					; program exported
	loadhr user_ntasks, r9
	loadlr 8, r4
	ucmprrr r4, r9, r5
	jmpgerl r5, count_ok
	loadlr m_many, r2
	loadlr 32, r3
	loadlr kp_1, r58
	jmpl kputs
kp_1:
	halt
count_ok:
	loadrh r9, ntasks
	loadlr 0, r4
init_loop:
	fjmperrl r4, r9, init_done
	mullrr 19, r4, r5
	addlrr task_table, r5, r5		; this task's block
	loadlr 1, r6
	loadrfhir r6, r5			; state = ready
	mullrr 2, r4, r7
	addlrr user_entries, r7, r7		; entry; user_entries + 2*i
	addlrr 1, r5, r6
	loadrfhir r7, r6
	mullrr 64, r4, r7
	addlrr stacks, r7, r7			; private stack
	addlrr 2, r5, r6
	loadrfhir r7, r6
	addlrr 1, r4, r4
	jmpl init_loop
init_done:
	loadlr 1, r6
	subrrr r9, r6, r5
	loadrh r5, cur_task			; so the first pick is 
						; task 0
	loadlr m_boot, r2
	loadlr 41, r3
	loadlr kp_2, r58
	jmpl kputs
kp_2:
	loadlr m_sched, r2
	loadlr 45, r3
	loadlr kp_3, r58
	jmpl kputs
kp_3:
	jmpl schedule

; kputs: r2 = word addr of string, r3 = byte length, return via r58
kputs:
	mullrr 4, r2, r0
	loadrr r3, r1
	intl 5
	jmpr r58

; schedule: round robin starting after the current task
schedule:
	loadhr cur_task, r10
	loadhr ntasks, r9
	loadlr 0, r15
sched_loop:
	fjmperrl r15, r9, sched_none
	addlrr 1, r10, r10
	fjmpnerrl r10, r9, sched_chk
	loadlr 0, r10
sched_chk:
	mullrr 19, r10, r11
	addlrr task_table, r11, r11
	loadfhirr r11, r12
	fjmperll r12, 1, sched_run
	addlrr 1, r15, r15
	jmpl sched_loop

sched_run:
	loadrh r10, cur_task
	loadlr 2, r13
	loadrfhir r13, r11		; state = running
	addlrr 1, r11, r12
	loadfhirr r12, r13
	loadrh r13, resume_pc
	addlrr 2, r11, r12
	loadfhirr r12, r63		; the task's own stack
	loadrr r11, r56
	addlrr 3, r56, r57
	loadfhirr r57, r0
	addlrr 4, r56, r57
	loadfhirr r57, r1
	addlrr 5, r56, r57
	loadfhirr r57, r2
	addlrr 6, r56, r57
	loadfhirr r57, r3
	addlrr 7, r56, r57
	loadfhirr r57, r4
	addlrr 8, r56, r57
	loadfhirr r57, r5
	addlrr 9, r56, r57
	loadfhirr r57, r6
	addlrr 10, r56, r57
	loadfhirr r57, r7
	addlrr 11, r56, r57
	loadfhirr r57, r8
	addlrr 12, r56, r57
	loadfhirr r57, r9
	addlrr 13, r56, r57
	loadfhirr r57, r10
	addlrr 14, r56, r57
	loadfhirr r57, r11
	addlrr 15, r56, r57
	loadfhirr r57, r12
	addlrr 16, r56, r57
	loadfhirr r57, r13
	addlrr 17, r56, r57
	loadfhirr r57, r14
	addlrr 18, r56, r57
	loadfhirr r57, r15
	loadlr 0, r56
	loadlr 0, r57
	intenl 11				; open int 11 for the trampoline only
	dropl tramp

sched_none:
	loadlr m_idle, r2
	loadlr 35, r3
	loadlr kp_4, r58
	jmpl kputs
kp_4:
	halt

fh_0:
	loadlr m_f0, r2
	loadlr 19, r3
	jmpl fault_common

fh_1:
	loadlr m_f1, r2
	loadlr 13, r3
	jmpl fault_common

fh_2:
	loadlr m_f2, r2
	loadlr 15, r3
	jmpl fault_common

fh_3:
	loadlr m_f3, r2
	loadlr 15, r3
	jmpl fault_common

fh_5:
	loadlr m_f5, r2
	loadlr 17, r3
	jmpl fault_common

fh_6:
	loadlr m_f6, r2
	loadlr 24, r3
	jmpl fault_common

fh_7:
	loadlr m_f7, r2
	loadlr 28, r3
	jmpl fault_common

fh_4:
	popr r54
	popr r55
	addlrr 1, r55, r56
	loadfhirr r56, r57
	fjmperll r57, 255, syscall
	pushr r55
	pushr r54
	loadlr m_f4, r2
	loadlr 18, r3
	jmpl fault_common

syscall:
	fjmperll r0, 0, sys_exit
	fjmperll r0, 1, sys_write
	fjmperll r0, 2, sys_getpid
	fjmperll r0, 3, sys_tick
	fjmperll r0, 4, sys_armed
sys_err:
	loadlr 4294967295, r0
sysret:
	addlrr 2, r55, r55
	pushr r55
	iret

; the trampoline has armed the tick timer; no task has run yet, so
; closing int 11 again leaves user code unable to touch the timer
sys_armed:
	intdisl 11
	jmpl sysret

sys_getpid:
	loadhr cur_task, r0
	jmpl sysret

sys_tick:
	fjmpnerll r55, tick_trap, sys_err
	loadhr cur_task, r56
	mullrr 19, r56, r56
	addlrr task_table, r56, r56
	addlrr 4, r56, r57
	loadrfhir r1, r57
	addlrr 5, r56, r57
	loadrfhir r2, r57
	addlrr 6, r56, r57
	loadrfhir r3, r57
	addlrr 7, r56, r57
	loadrfhir r4, r57
	addlrr 8, r56, r57
	loadrfhir r5, r57
	addlrr 9, r56, r57
	loadrfhir r6, r57
	addlrr 10, r56, r57
	loadrfhir r7, r57
	addlrr 11, r56, r57
	loadrfhir r8, r57
	addlrr 12, r56, r57
	loadrfhir r9, r57
	addlrr 13, r56, r57
	loadrfhir r10, r57
	addlrr 14, r56, r57
	loadrfhir r11, r57
	addlrr 15, r56, r57
	loadrfhir r12, r57
	addlrr 16, r56, r57
	loadrfhir r13, r57
	addlrr 17, r56, r57
	loadrfhir r14, r57
	addlrr 18, r56, r57
	loadrfhir r15, r57
	popr r58				; r0, pushed by tick_stub
	addlrr 3, r56, r57
	loadrfhir r58, r57
	popr r58				; timer id
	popr r58				; elapsed ms
	popr r58				; interrupted pc
	addlrr 1, r56, r57
	loadrfhir r58, r57
	addlrr 2, r56, r57
	loadrfhir r63, r57
	loadlr 1, r58
	loadrfhir r58, r56			; state = ready
	loadlr m_tick, r2
	loadlr 36, r3
	loadlr kp_5, r58
	jmpl kputs
kp_5:
	jmpl schedule

sys_exit:
	loadhr cur_task, r10
	mullrr 19, r10, r11
	addlrr task_table, r11, r11
	loadlr 0, r13
	loadrfhir r13, r11
	jmpl schedule

; write: the buffer must lie between the end of code and kdata_start
sys_write:
	mulllr kcode_end, 4, r10
	mulllr kdata_start, 4, r11
	ucmprrr r1, r10, r12
	jmpgerl r12, w_ok1
	jmpl sys_err
w_ok1:
	ucmprrr r11, r1, r12
	jmpgerl r12, w_ok2
	jmpl sys_err
w_ok2:
	addrrr r1, r2, r13
	ucmprrr r13, r1, r12
	jmpgerl r12, w_ok3
	jmpl sys_err
w_ok3:
	ucmprrr r11, r13, r12
	jmpgerl r12, w_ok4
	jmpl sys_err
w_ok4:
	loadrr r1, r0
	loadrr r2, r1
	intl 5
	loadrr r2, r0
	jmpl sysret

fault_common:
	popr r54
	popr r55
	loadrr r2, r56
	loadrr r3, r57
	loadlr m_fault, r2
	loadlr 7, r3
	loadlr kp_6, r58
	jmpl kputs
kp_6:
	loadrr r56, r2
	loadrr r57, r3
	loadlr kp_7, r58
	jmpl kputs
kp_7:
	loadhr cur_task, r10
	mullrr 19, r10, r11
	addlrr task_table, r11, r11
	loadfhirr r11, r12
	fjmperll r12, 2, kill_task
	loadlr m_panic, r2
	loadlr 41, r3
	loadlr kp_8, r58
	jmpl kputs
kp_8:
	halt
kill_task:
	loadlr m_killed, r2
	loadlr 20, r3
	loadlr kp_9, r58
	jmpl kputs
kp_9:
	loadlr 0, r13
	loadrfhir r13, r11
	jmpl schedule
kcode_end:

.data
				; user-visible kernel data
resume_pc: .word 0
tramp_status: .word 0
stacks: .word x511 0
				; kernel data
kdata_start: .word 0
idt_0: .word 0
idt_1: .word 0
idt_2: .word 0
idt_3: .word 0
idt_4: .word 0
idt_5: .word 0
idt_6: .word 0
idt_7: .word 0
cur_task: .word 0
ntasks: .word 0
task_table: .word x150 0
.word 0
m_boot: .word "tenu"
	.word "is k"
	.word "erne"
	.word "l: i"
	.word "dt s"
	.word "et, "
	.word "memo"
	.word "ry p"
	.word "rote"
	.word "cted"
	.word "\n\0\0\0"
m_sched: .word "tenu"
	.word "is k"
	.word "erne"
	.word "l: p"
	.word "reem"
	.word "ptiv"
	.word "e sc"
	.word "hedu"
	.word "ler "
	.word "star"
	.word "ting"
	.word "\n\0\0\0"
m_fault: .word "faul"
	.word "t: \0"
m_killed: .word "kern"
	.word "el: "
	.word "task"
	.word " kil"
	.word "led\n"
m_panic: .word "kern"
	.word "el: "
	.word "PANI"
	.word "C (f"
	.word "ault"
	.word " in "
	.word "kern"
	.word "el),"
	.word " hal"
	.word "ting"
	.word "\n\0\0\0"
m_idle: .word "kern"
	.word "el: "
	.word "no r"
	.word "unna"
	.word "ble "
	.word "task"
	.word "s, h"
	.word "alti"
	.word "ng\n\0"
m_tick: .word "kern"
	.word "el: "
	.word "time"
	.word "r ti"
	.word "ck, "
	.word "swit"
	.word "chin"
	.word "g ta"
	.word "sks\n"
m_order: .word "kern"
	.word "el: "
	.word "bad "
	.word "link"
	.word " ord"
	.word "er, "
	.word "user"
	.word " pro"
	.word "gram"
	.word " mus"
	.word "t co"
	.word "me f"
	.word "irst"
	.word "\n\0\0\0"
m_many: .word "kern"
	.word "el: "
	.word "too "
	.word "many"
	.word " tas"
	.word "ks, "
	.word "halt"
	.word "ing\n"
m_f0: .word "malf"
	.word "orme"
	.word "d by"
	.word "teco"
	.word "de\n\0"
m_f1: .word "heap"
	.word " ove"
	.word "rrun"
	.word "\n\0\0\0"
m_f2: .word "divi"
	.word "de b"
	.word "y ze"
	.word "ro\n\0"
m_f3: .word "modu"
	.word "lo b"
	.word "y ze"
	.word "ro\n\0"
m_f4: .word "inva"
	.word "lid "
	.word "inte"
	.word "rrup"
	.word "t\n\0\0"
m_f5: .word "inva"
	.word "lid "
	.word "regi"
	.word "ster"
	.word "\n\0\0\0"
m_f6: .word "inva"
	.word "lid "
	.word "doub"
	.word "le r"
	.word "egis"
	.word "ter\n"
m_f7: .word "memo"
	.word "ry p"
	.word "ermi"
	.word "ssio"
	.word "n vi"
	.word "olat"
	.word "ion\n"
kdata_end: .word 0
