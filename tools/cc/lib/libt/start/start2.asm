_start_2:			; first routine run by _start, before f__init
	popr r0			; return address into _start
	popr r1			; argument count not needed

				; set up the fault handlers
	loadlr __idt_0, r62
	loadlh __fault_handler_0, __idt_0
	loadlh __fault_handler_1, __idt_1
	loadlh __fault_handler_2, __idt_2
	loadlh __fault_handler_3, __idt_3
	loadlh __fault_handler_4, __idt_4
	loadlh __fault_handler_5, __idt_5
	loadlh __fault_handler_5, __idt_6
	loadlh __fault_handler_7, __idt_7

	pushl 0			; 0 values returned
	jmpr r0			; return into _start

_start_3:			; between f__init and main()
	popr r0			; return address, the shutdown code in _start
	popr r1			; argument count not needed
	popr r1			; main()

	pushl 0			; 0 arguments passed
	pushr r0		; main() returns to the shutdown code
	dropr r1		; enter user mode into main()

__fault_handler_0:		; malformed bytecode
	pushl __fault_handler_0_ret_0
	jmpl __fault_pban	; print a lil banner
__fault_handler_0_ret_0:
	printl "malf"
	printl "orme"
	printl "d by"
	printl "teco"
	printl "de\n\0"

	halt

__fault_handler_1:		; heap overrun
	pushl __fault_handler_1_ret_0
	jmpl __fault_pban	; print a lil banner
__fault_handler_1_ret_0:
	printl "heap"
	printl " ove"
	printl "rrun"
	printl "\n\0\0\0"

	halt

__fault_handler_2:		; divide by zero
	pushl __fault_handler_2_ret_0
	jmpl __fault_pban	; print a lil banner
__fault_handler_2_ret_0:
	printl "divi"
	printl "de b"
	printl "y ze"
	printl "ro\n\0"

	halt

__fault_handler_3:		; modulo by zero
	pushl __fault_handler_3_ret_0
	jmpl __fault_pban	; print a lil banner
__fault_handler_3_ret_0:
	printl "modu"
	printl "lo b"
	printl "y ze"
	printl "ro\n\0"

	halt

__fault_handler_4:		; invalid interrupt
	pushl __fault_handler_4_ret_0
	jmpl __fault_pban	; print a lil banner
__fault_handler_4_ret_0:
	printl "inva"
	printl "lid "
	printl "inte"
	printl "rrup"
	printl "t\n\0\0"

	halt

__fault_handler_5:		; invalid register
	pushl __fault_handler_5_ret_0
	jmpl __fault_pban	; print a lil banner
__fault_handler_5_ret_0:
	printl "inva"
	printl "lid "
	printl "regi"
	printl "ster"
	printl "\n\0\0\0"

	halt

__fault_handler_7:		; memory permission violation
	pushl __fault_handler_7_ret_0
	jmpl __fault_pban	; print a lil banner
__fault_handler_7_ret_0:
	printl "memo"
	printl "ry p"
	printl "ermi"
	printl "ssio"
	printl "n\n\0\0"

	halt

__fault_pban:			; print a lil banner
	popr r54		; return address

	printl "Faul"
	printl "t: \0"

	jmpr r54		; return

.data
__idt_0:	.word 0		; malformed bytecode
__idt_1:	.word 0		; heap overrun
__idt_2:	.word 0		; divide by zero
__idt_3:	.word 0		; modulo by zero
__idt_4:	.word 0		; invalid interrupt
__idt_5:	.word 0		; invalid register
__idt_6:	.word 0		; invalid double register
__idt_7:	.word 0		; memory permission
