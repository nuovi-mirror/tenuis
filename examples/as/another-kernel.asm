entry _start

kcode_start:					; start of kernel code
_start:						; entry point
	mulllr k_kernelm_start, 4, r0
	loadhr k_kernelm_start_len, r1
	mullrr 4, r1, r1
	pushr r0
	pushr r1
	pushl 2
	pushl _start_l0
	jmpl k_kprint

_start_l0:
	popr r0					; return count
	jmpl idt_init

idt_init:					; IDT setup
	mulllr k_kernelm_idtinit, 4, r0		; word addr -> byte addr
	loadhr k_kernelm_idtinit_len, r1
	mullrr 4, r1, r1			; words -> bytes
	pushr r0
	pushr r1
	pushl 2
	pushl idt_init_l0
	jmpl k_kprint

idt_init_l0:
	popr r0					; return count
	loadlr idt_0, r62
	loadlh fh_0, idt_0
	loadlh fh_1, idt_1
	loadlh fh_2, idt_2
	loadlh fh_3, idt_3
	loadlh fh_4, idt_4
	loadlh fh_5, idt_5
	loadlh fh_6, idt_6
	loadlh fh_7, idt_7

	mulllr k_kernelm_uintd, 4, r0
	loadhr k_kernelm_uintd_len, r1
	mullrr 4, r1, r1
	pushr r0
	pushr r1
	pushl 2
	pushl idt_init_l2
	jmpl k_kprint

idt_init_l2:
	popr r0					; return count
	loadlr 254, r0				; which interrupts to disable
k_dintl:					; loop label
	intdisr r0				; disable the interrupt
	loopnzrl r0, k_dintl			; loop


	loadlr kcode_start, r0
	subllr kcode_end, kcode_start, r1
	loadlr 13, r2				; kernel code, RXS
	memmodrrr r0, r1, r2

	loadlr kdata_start, r0
	subllr kdata_end, kdata_start, r1
	loadlr 11, r2
	memmodrrr r0, r1, r2			; kernel data, RWS

	jmpl k_start

k_start:					; kerenl logic start
	mulllr k_kernelm_usr, 4, r0
	loadhr k_kernelm_usr_len, r1
	mullrr 4, r1, r1
	pushr r0
	pushr r1
	pushl 2
	pushl k_start_l0
	jmpl k_kprint

k_start_l0:
	popr r0					; return count
	dropl f_main


k_halt:						; halt the processor
	mulllr k_kernelm_halt, 4, r0		; word addr -> byte addr
	loadhr k_kernelm_halt_len, r1
	mullrr 4, r1, r1			; words -> bytes
	pushr r0				; arg 1: str
	pushr r1				; arg 2: len
	pushl 2					; arg count
	pushl k_halt_l1				; return address
	jmpl k_kprint
k_halt_l1:
	popr r0					; return count
	halt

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
	mulllr k_kernelm_syscf, 4, r54
	loadhr k_kernelm_syscf_len, r55
	mullrr 4, r55, r55
	pushr r54
	pushr r55
	pushl 2
	pushl syscall_l0
	jmpl k_kprint

syscall_l0:
	popr r54				; return count
	loadhr k_iobuff_len, r55
	pushr r0
	pushr r55
	pushl k_iobuff
	pushl 3					; arg count
	pushl syscall_l1			; return address
	jmpl k_kwordtostr

syscall_l1:
	popr r54				; return count
	popr r55				; string length (bytes)
	mulllr k_iobuff, 4, r54			; word addr -> byte addr
	pushr r54				; arg 1: str
	pushr r55				; arg 2: len
	pushl 2					; arg count
	pushl syscall_l2			; return address
	jmpl k_kprint

syscall_l2:
	popr r54				; return count

	mulllr k_kernelm_nl, 4, r54		; newline
	pushr r54
	pushl 1
	pushl 2
	pushl syscall_l3
	jmpl k_iowrite_stdout

syscall_l3:
	popr r54				; return count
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

syscall_halt:					; halt the thing
	jmpl k_halt

syscall_write_l0:
	popr r54				; return count
	loadrr r2, r0				; written = size
	jmpl syscall_end
	
						; faults
fh_4:						; inval int OR syscall
	popr r54				; code
	popr r55				; addr
	addlrr 1, r55, r56
	loadfhirr r56, r57
	fjmperll r57, 255, fh_4_syscall
	jmpl fh_fault

fh_4_syscall:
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

k_kernelm:		.word "kern"		; "kernel: "
			.word "el: "
k_kernelm_len:		.word 2

k_kernelm_halt:		.word "halt"		; "halting\n"
			.word "ing\n"
k_kernelm_halt_len:	.word 2

k_kernelm_start:	.word "star"
			.word "ted\n"
k_kernelm_start_len:	.word 2

k_kernelm_idtinit:	.word "init"		; "initializing the fault table...\n"
			.word "iali"
			.word "zing"
			.word " the"
			.word " fau"
			.word "lt t"
			.word "able"
			.word "...\n"
k_kernelm_idtinit_len:	.word 8

k_kernelm_uintd:	.word "disa"
			.word "blin"
			.word "g us"
			.word "ermo"
			.word "de i"
			.word "nter"
			.word "rupt"
			.word "s..\n"
k_kernelm_uintd_len:	.word 8

k_kernelm_fault:	.word "faul"		; "fault: "
			.word "t: \n"
k_kernelm_fault_len:	.word 2

k_kernelm_usr:		.word "drop"		; "dropping to user mode..\n"
			.word "ping"
			.word " to "
			.word "user"
			.word " mod"
			.word "e..\n"
k_kernelm_usr_len:	.word 6

k_kernelm_syscf:	.word "sysc"
			.word "all\n"
k_kernelm_syscf_len:	.word 2

k_kernelm_nl:		.word "\n\0\0\0"	; 1 byte used

k_iobuff:		.word x16 0
k_iobuff_len:		.word 16


kdata_end:	.word 0				; end of kernel data

udata_start:	.word 0				; start of user data

user_data:		.word "Hell"
			.word "o Fr"
			.word "om U"
			.word "serl"
			.word "and!"
			.word "\n\0\0\0"
user_data_len:		.word 21		; bytes, not counting padding

udata_end:	.word 0				; end of user data
