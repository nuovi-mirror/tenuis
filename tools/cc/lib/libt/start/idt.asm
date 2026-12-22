__libt_init_idt:		; libt IDT init entry
	popr r0			; return address
	poph __libt_garbage	; not needed
	poph __libt_garbage	; not needed
	pushr r0		; so it is on the stack for later

	loadlr __idt_0, r62	; the IDT base pointer
				; the fake IDT
	loadlh __fault_handler_central, __idt_0
	loadlh __fault_handler_central, __idt_1
	loadlh __fault_handler_central, __idt_2
	loadlh __fault_handler_central, __idt_3
	loadlh __fault_handler_central, __idt_4
	loadlh __fault_handler_central, __idt_5
	loadlh __fault_handler_central, __idt_6
	loadlh __fault_handler_central, __idt_7
				; the real IDT
	loadlh __fault_handler_0, __ridt_0
	loadlh __fault_handler_1, __ridt_1
	loadlh __fault_handler_2, __ridt_2
	loadlh __fault_handler_3, __ridt_3
	loadlh __fault_handler_4, __ridt_4
	loadlh __fault_handler_5, __ridt_5
	loadlh __fault_handler_5, __ridt_6
	loadlh __fault_handler_7, __ridt_7

	jmps			; since we got it on the stack earlier

__fault_handler_central:	; central entry for handlers 
				; print a banner
	pushl __fault_handler_central_l0
	jmpl __fault_pban
__fault_handler_central_l0:
	popr r54		; return address
	popr r55		; fault code
	pushr r54		; so the return is on the stack for later
	addlrr __ridt_0, r45, r56
	pushl __fault_handler_central_l1
	jmpr r56		; dispatch
__fault_handler_central_l1:
	iret			; since we got the return onto
				; the stack earlier


__fault_handler_0:		; malformed bytecode
	printl "malf"
	printl "orme"
	printl "d by"
	printl "teco"
	printl "de\n\0"

	halt

__fault_handler_1:		; heap overrun
	printl "heap"
	printl " ove"
	printl "rrun"
	printl "\n\0\0\0"

	halt

__fault_handler_2:		; divide by zero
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
	pushr r0		; save stuff
	pushr r1
	loadlr __idt_ban, r0
	loadhr __idt_ban_len, r1
	intl 5
	popr r1			; restore stuff
	popr r0
	jmpr r54		; return

.data
				; the fake IDT table
__idt_0:	.word 0		; malformed bytecode
__idt_1:	.word 0		; heap overrun
__idt_2:	.word 0		; divide by zero
__idt_3:	.word 0		; modulo by zero
__idt_4:	.word 0		; invalid interrupt
__idt_5:	.word 0		; invalid register
__idt_6:	.word 0		; invalid double register
__idt_7:	.word 0		; memory permission

				; the real IDT table
__ridt_0:	.word 0		; malformed bytecode
__ridt_1:	.word 0		; heap overrun
__ridt_2:	.word 0		; divide by zero
__ridt_3:	.word 0		; modulo by zero
__ridt_4:	.word 0		; invalid interrupt
__ridt_5:	.word 0		; invalid register
__ridt_6:	.word 0		; invalid double register
__ridt_7:	.word 0		; memory permission



__idt_ban:	.word x2 "Fault: "
__idt_ban_len:	.word 2

__idt_0_msg:	.word x5 "Malformed Bytecode!\n"
__idt_0_msg_len:.word 5
