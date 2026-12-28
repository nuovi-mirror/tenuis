entry _start
stack 0

.define K_PRINT(MSG, LEN) \			; easy macro for printing
	pushr r0 \
	pushr r1 \
	mulllr MSG, 4, r0 \
	loadhr LEN, r1 \
	mullrr 4, r1, r1 \
	pushr r0 \
	pushr r1 \
	pushl 2 \
	pushl K_PRINT_ret@ \
	jmpl k_kprint \
K_PRINT_ret@: \
	popr r0 \
	popr r1 \
	popr r0

.define K_ERRPRINT(MSG, LEN) \
	K_PRINT(k_kernelm_err, k_kernelm_err_len) \
	K_PRINT(MSG, LEN)

.define K_WORDTOSTR(BUFF, LEN, WORD) \
	loadrr r0, r60 \
	pushr WORD \
	pushh LEN \
	pushl BUFF \
	pushl 3 \
	pushl K_WORDTOSTR_ret@ \
	jmpl k_kwordtostr \
K_WORDTOSTR_ret@: \
	popr r0 \				; return count
	loadrr r60, r0

.define K_SEED() \
	K_PRINT(k_kernelm_seedr, k_kernelm_seedr_len) \
	pushr r0 \
	pushr r1 \
	loadlr k_seed, r0 \
	loadhr k_seed_len, r1 \
	intl 1 \
	popr r1 \
	popr r0

.define K_KSTACK() \				; swap to a kernel stack
	loadrh r63, user_sp \
	loadhr k_sp, r63

.define K_USTACK() \				; swap to a user stack
	loadrh r63, k_sp \
	loadhr user_sp, r63

.define KERNEL_CLOCK 0
.define KERNEL_CLOCK_MS 80

kcode_start:					; start of kernel code
_start:						; entry point
						; set up a stack
	loadlr k_stack_start, r63
	loadlh user_stack_start, user_sp
	loadrh r63, k_sp

	K_PRINT(k_kernelm_start, k_kernelm_start_len)

	K_PRINT(k_kernelm_sguard, k_kernelm_sguard_len)
	loadlr 1, r1				; 1 word
	loadlr 0, r2				; no permissions

	loadlr k_stack_start_guard, r0
	memmodrrr r0, r1, r2

	loadlr k_stack_end_guard, r0
	memmodrrr r0, r1, r2

	loadlr user_stack_start_guard, r0
	memmodrrr r0, r1, r2

	loadlr user_stack_end_guard, r0
	memmodrrr r0, r1, r2

	jmpl idt_init

idt_init:					; IDT setup
	K_PRINT(k_kernelm_idtinit, k_kernelm_idtinit_len)
	loadlr idt_0, r62
	loadlh fh_0, idt_0
	loadlh fh_1, idt_1
	loadlh fh_2, idt_2
	loadlh fh_3, idt_3
	loadlh fh_4, idt_4
	loadlh fh_5, idt_5
	loadlh fh_6, idt_6
	loadlh fh_7, idt_7

	K_PRINT(k_kernelm_uintd, k_kernelm_uintd_len)
	loadlr 254, r0				; which interrupts to disable
k_dintl:					; loop label
	intdisr r0				; disable the interrupt
	floopnzrl r0, k_dintl			; loop


	loadlr kcode_start, r0
	subllr kcode_end, kcode_start, r1
	loadlr 13, r2				; kernel code, RXS
	memmodrrr r0, r1, r2

	loadlr kdata_start, r0
	subllr kdata_end, kdata_start, r1
	loadlr 11, r2
	memmodrrr r0, r1, r2			; kernel data, RWS

	jmpl k_start

k_tinit_fail:
	K_ERRPRINT(k_kernelm_tinitf, k_kernelm_tinitf_len)
	jmpl k_halt

k_start:					; kerenl logic start
	K_SEED()

	K_PRINT(k_kernelm_tinit, k_kernelm_tinit_len)
	pushl k_thit
	pushl KERNEL_CLOCK
	pushl KERNEL_CLOCK_MS
	intl 11
	loadrh r0, k_temp
	popr r0
	fjmpnerll r0, 0, k_tinit_fail
	loadhr k_temp, r0

	K_PRINT(k_kernelm_usr, k_kernelm_usr_len)
	K_USTACK()
	dropl f_main


k_halt:						; halt the processor
	K_PRINT(k_kernelm_halt, k_kernelm_halt_len)
	halt

k_thit:						; timer tick
	K_PRINT(k_kernelm_thit, k_kernelm_thit_len)
	pushh k_tempt_0
	pushh k_tempt_1

	K_SEED()

						; restart the timer
	addlhh 1, k_timer_count, k_timer_count
	pushl k_thit
	pushl KERNEL_CLOCK
	pushl KERNEL_CLOCK_MS
	intl 11
	loadrh r0, k_temp
	popr r0
	fjmpnerll r0, 0, k_tinit_fail
	loadhr k_temp, r0

	tret
	

						; kernel routines
k_iowrite_stdout:				; stdout write
	popr r54				; return address
	popr r55				; not needed
	popr r55				; len (bytes)
	popr r56				; str (byte address)

	pushr r0
	pushr r1

	loadrr r56, r0
	loadrr r55, r1
	intl 5

	popr r1
	popr r0
	pushl 0					; return count
	jmpr r54

k_kwordtostr:					; word -> string
						; args, in push order: num, size (words),
						; buff (WORD address)
						; returns the string length in bytes
	popr r54				; return address
	popr r55				; not needed
	popr r55				; buff (word address)
	popr r56				; size (words)
	popr r57				; num

	pushr r0
	pushr r1
	pushr r2

	loadrr r57, r0				; int 2: r0 = number
	loadrr r55, r1				; r1 = buffer (word address)
	loadrr r56, r2				; r2 = buffer size (words)
	intl 2					; r0 = words written, 0 = didn't fit

	loadlr 0, r59				; length so far
	fjmpzrl r0, k_kwordtostr_l1		; nothing written, length 0
	mullrr 4, r55, r58			; byte address of the buffer
k_kwordtostr_l0:				; scan for the NUL
	loadlr 0, r57				; bloadfhirr only sets the low byte
	bloadfhirr r58, r57
	fjmperll r57, 0, k_kwordtostr_l1
	addlrr 1, r58, r58
	addlrr 1, r59, r59
	jmpl k_kwordtostr_l0

k_kwordtostr_l1:
	popr r2
	popr r1
	popr r0
	pushr r59				; return 1: length in bytes
	pushl 1					; return count
	jmpr r54

k_kprint:					; kernel print wrapper
	popr r57				; return address
	popr r58				; not needed
	popr r58				; len (bytes)
	popr r59				; str (byte address)

						; print the "kernel: " prefix
	mulllr k_kernelm, 4, r54		; word addr -> byte addr
	loadhr k_kernelm_len, r55
	mullrr 4, r55, r55			; words -> bytes
	pushr r54				; arg 1: str
	pushr r55				; arg 2: len
	pushl 2					; arg count
	pushl k_kprint_l0			; return address
	jmpl k_iowrite_stdout
k_kprint_l0:
	popr r54				; return count

						; print the caller's string
	pushr r59				; arg 1: str
	pushr r58				; arg 2: len
	pushl 2					; arg count
	pushl k_kprint_l1			; return address
	jmpl k_iowrite_stdout
k_kprint_l1:
	popr r54				; return count

	pushl 0					; return count
	jmpr r57

						; syscalls
syscall:					; syscall entry point
	K_PRINT(k_kernelm_syscf, k_kernelm_syscf_len)
	K_WORDTOSTR(k_iobuff, k_iobuff_len, r0)
	popr r56				; string length (bytes)
	addlrr 3, r56, r56			; round up to whole words
	divlrr 4, r56, r56
	loadrh r56, k_temp
	K_PRINT(k_iobuff, k_temp)
	mulllr k_kernelm_nl, 4, r54		; newline, no prefix
	pushr r54
	pushl 1
	pushl 2
	pushl syscall_nl
	jmpl k_iowrite_stdout
syscall_nl:
	popr r54				; return count
	K_SEED()

	fjmperll r0, 0, syscall_write
	fjmperll r0, 1, syscall_halt
	jmpl k_halt				; invalid syscall

syscall_end:
	jmps					; return

syscall_write:					; write
						; fd, buff, size -> written
						; ignores fd, stdout only
						; for now
	mullrr 4, r1, r54			; buff: word addr -> byte addr
	pushr r54				; arg 1: str
	pushr r2				; arg 2: len (bytes)
	pushl 2					; arg count
	pushl syscall_write_l0			; return address
	jmpl k_iowrite_stdout

syscall_write_l0:
	popr r54				; return count
	loadrr r2, r0				; written = size
	jmpl syscall_end
	

syscall_halt:					; halt the thing
	jmpl k_halt

syscall_rand:					; generate random data
						; buff
	pushr r0
	pushr r2
	loadhr k_seed_len, r0
	loadhr k_seed, r2
	floopcopyfhirfhirr r2, r1, r0
	popr r2
	popr r0
	jmpl syscall_end


						; faults
fh_4:						; inval int OR syscall
	popr r54				; code
	popr r55				; addr
	K_KSTACK()
	addlrr 1, r55, r56
	loadfhirr r56, r57
	fjmperll r57, 255, fh_4_syscall
	jmpl fh_fault

fh_4_syscall:
	K_USTACK()
	pushr r55				; save this
	pushl fh_4_l0				; address to return to
	jmpl syscall				; syscall

fh_4_l0:					; syscall was valid
	popr r55
	addlrr 2, r55, r55
	pushr r55
	iret					; return from interrupt

fh_0:
fh_1:
fh_2:
fh_3:
fh_5:
fh_6:
fh_7:
	K_KSTACK()
	jmpl fh_fault

fh_fault:
	mulllr k_kernelm_fault, 4, r0
	loadhr k_kernelm_fault_len, r1
	mullrr 4, r1, r1
	pushr r0
	pushr r1
	pushl 2
	pushl fh_halt
	jmpl k_iowrite_stdout

fh_halt:
	halt

kcode_end:					; kernel of code end

f_main:						; dummy user code
	loadlr 0, r0				; write
	loadlr user_data, r1			; data
	loadhr user_data_len, r2		; len (the VALUE stored there)
	intl 255				; syscall
	loadlr 1, r0				; halt
	intl 255				; syscall

.data						; kernel data
kdata_start:		.word 0			; start of kernel data

						; IDT area
idt_0:			.word 0			; malformed input
idt_1:			.word 0			; heap overrun
idt_2:			.word 0			; div by zero
idt_3:			.word 0			; mod by zero
idt_4:			.word 0			; invalid interrupt
idt_5:			.word 0			; invalid register
idt_6:			.word 0			; invalid double register
idt_7:			.word 0			; permission violation

k_timer_count:		.word 0

k_kernelm:		.word x2 "kernel: "
k_kernelm_len:		.word 2

k_kernelm_halt:		.word x2 "halting\n"
k_kernelm_halt_len:	.word 2

k_kernelm_start:	.word x2 "started\n"
k_kernelm_start_len:	.word 2

k_kernelm_idtinit:	.word x8 "initializing the fault table..\n"
k_kernelm_idtinit_len:	.word 8

k_kernelm_uintd:	.word x8 "disabling usermode interrupts..\n"
k_kernelm_uintd_len:	.word 8

k_kernelm_fault:	.word x2 "fault: \n"
k_kernelm_fault_len:	.word 2

k_kernelm_err:		.word x2 "error: "
k_kernelm_err_len:	.word 2

k_kernelm_tinitf:	.word x5 "timer init failed!\n"
k_kernelm_tinitf_len:	.word 5

k_kernelm_usr:		.word x6 "dropping to user mode..\n"
k_kernelm_usr_len:	.word 6

k_kernelm_syscf:	.word x2 "syscall\n"
k_kernelm_syscf_len:	.word 2

k_kernelm_tinit:	.word x6 "setting up the timer..\n"
k_kernelm_tinit_len:	.word 6

k_kernelm_thit:		.word x3 "timer hit!\n"
k_kernelm_thit_len:	.word 3

k_kernelm_seedr:	.word x7 "refreshing random seed..\n"
k_kernelm_seedr_len:	.word 7

k_kernelm_sguard:	.word x6 "protecting the stacks..\n"
k_kernelm_sguard_len:	.word 6

k_kernelm_nl:		.word "\n\0\0\0"	; 1 byte used

k_iobuff:		.word x16 0
k_iobuff_len:		.word 16


k_temp:			.word 0

k_tempt_0:		.word 0
k_tempt_1:		.word 0
k_tempt_2:		.word 0
k_tempt_3:		.word 0

k_zero:			.word 0
k_one:			.word 1

k_seed:			.word x8 0
k_seed_len:		.word 8

k_sp:			.word 0			; kernel stack pointer
k_stack_start_guard:	.word 0			; to prevent underflows
k_stack_start:					; kernel stack start
k_stack:		.word x128 0		; kernel stack data
k_stack_end:					; kernel stack end
k_stack_end_guard:	.word 0			; to prevent underflows
			.word x2 0		; room for the fault frame

kdata_end:		.word 0			; end of kernel data
udata_start:		.word 0			; start of user data

user_data:		.word x6 "Hello From Userland!\n"
user_data_len:		.word 21		; bytes, not counting padding

user_sp:		.word 0			; user sp
user_stack_start_guard:	.word 0			; to prevent underflows
user_stack_start:				; user stack start
user_stack_data:	.word x128 0		; user stack data
user_stack_end:					; user stack end
user_stack_end_guard:	.word 0			; to prevent overflows
			.word x2 0		; room for the fault frame

udata_end:		.word 0			; end of user data
