				; registers r54, r55 and r56 reserved
				; for sub-fault handlers
_start_2:			; between _start and main()
	popr r0			; _start
	popr r1			; argument count not needed
	popr r1			; main()

				; set up the fault handlers
	loadlr __idt_0, r62
	loadlh __fault_handler_0, __idt_0
	loadlh __fault_handler_1, __idt_1
	loadlh __fault_handler_2, __idt_2
	loadlh __fault_handler_3, __idt_3
	loadlh __fault_handler_4, __idt_4
	loadlh __fault_handler_5, __idt_5

	pushl 0			; 0 arguents passed
	pushr r0		; _start
	jmpr r1			; return

				; fault handlers

__fault_handler_0:		; malformed bytecode
	popr r58		; fault code
	popr r57		; faulting instruction
	pushl __fault_handler_0_ret_0
	jmpl __fault_pban	; print a lil banner
__fault_handler_0_ret_0:
	printl "malf"
	printl "orme"
	printl "d by"
	printl "teco"
	printl "de\0\0"

	jmpl __fault_halt

__fault_handler_1:		; heap overrun
	popr r58		; fault code
	popr r57		; faulting instruction
	pushl __fault_handler_1_ret_0
	jmpl __fault_pban	; print a lil banner
__fault_handler_1_ret_0:
	printl "heap"
	printl " ove"
	printl "rrun"
	printl "\n\0\0\0"

	jmpl __fault_halt

__fault_handler_2:		; divide by zero
	popr r58		; fault code
	popr r57		; faulting instruction
	pushl __fault_handler_2_ret_0
	jmpl __fault_pban	; print a lil banner
__fault_handler_2_ret_0:
	printl "divi"
	printl "de b"
	printl "y ze"
	printl "ro\n\0"

	jmpl __fault_halt

__fault_handler_3:		; modulo by zero
	popr r58		; fault code
	popr r57		; faulting instruction
	pushl __fault_handler_3_ret_0
	jmpl __fault_pban	; print a lil banner
__fault_handler_3_ret_0:
	printl "modu"
	printl "lo b"
	printl "y ze"
	printl "ro\n\0"

	jmpl __fault_halt

__fault_handler_4:		; invalid interrupt
	popr r58		; fault code
	popr r57		; faulting instruction
	pushl __fault_handler_4_ret_0
	jmpl __fault_pban	; print a lil banner
__fault_handler_4_ret_0:
	printl "inva"
	printl "lid "
	printl "inte"
	printl "rrup"
	printl "t\n\0\0"

	jmpl __fault_halt

__fault_handler_5:
	popr r58		; fault code
	popr r57		; faulting instruction
	pushl __fault_handler_5_ret_0
	jmpl __fault_pban	; print a lil banner
__fault_handler_5_ret_0:
	printl "inva"
	printl "lid "
	printl "regi"
	printl "ster"
	printl "\n\0\0\0"

	jmpl __fault_halt

__fault_pban:			; print a lil banner
	popr r54		; return address

	printl "Faul"
	printl "t: \0"

	jmpr r54		; return

__fault_paddr:			; print an address
	popr r54		; return addres
	popr r55		; load the address
	loadfhirr r55, r56	; the instruction

				; print the address
	pushr r0
	pushr r1
	pushr r2

	loadrr r55, r0
	loadlr __strbuff, r1
	loadlr 3, r2
	intl 2
	loadlr __strbuff, r0
	intl 0

	popr r2
	popr r1
	popr r0

	printl ": \0\0"
				; print the data
	pushr r0
	pushr r1
	pushr r2

	loadrr r56, r0
	loadlr __strbuff, r1
	loadlr 3, r2
	intl 2
	loadlr __strbuff, r0
	intl 0

	popr r2
	popr r1
	popr r0


	printl "\n\0\0\0"
	jmpr r54		; return

__fault_halt:			; halt the vm
	printl "halt"
	printl "ing "
	printl "the "
	printl "proc"
	printl "esso"
	printl "r\n\0\0"

	halt			; just this one opcode
	

.data
__idt_0:	.word 0		; malformed bytecode
__idt_1:	.word 0		; heap overrun
__idt_2:	.word 0		; divide by zero
__idt_3:	.word 0		; modulo by zero
__idt_4:	.word 0		; invalid interrupt
__idt_5:	.word 0		; invalid register
__strbuff:	.word x3 0	; buffer for interrupt 2
