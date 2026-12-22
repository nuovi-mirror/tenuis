__libt_init_idt:		; libt IDT init entry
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
	loadlh __fault_handler_6, __ridt_6
	loadlh __fault_handler_7, __ridt_7
				; IDT message dispatch table
	loadlh __idt_msg_0_data, __idt_msg_0
	loadlh __idt_msg_1_data, __idt_msg_1
	loadlh __idt_msg_2_data, __idt_msg_2
	loadlh __idt_msg_3_data, __idt_msg_3
	loadlh __idt_msg_4_data, __idt_msg_4
	loadlh __idt_msg_5_data, __idt_msg_5
	loadlh __idt_msg_6_data, __idt_msg_6
	loadlh __idt_msg_7_data, __idt_msg_7

	jmps			; since we got it on the stack earlier

__fault_handler_central:	; central entry for handlers 
				; print a banner
	pushl __fault_handler_central_l0
	jmpl __fault_pban
__fault_handler_central_l0:
	popr r55		; fault code (top of stack)
	popr r54		; faulting address
	pushr r54		; kept for iret
	addlrr __ridt_0, r55, r56
	addlrr __idt_msg_0, r55, r57
	addlrr __idt_msg_0_len, r55, r58
	pushr r0
	pushr r1
	loadfhirr r57, r0
	loadfhirr r58, r1
	intl 0
	loadlr __idt_endmsg, r0
	loadhr __idt_endmsg_len, r1
	intl 0
	popr r1
	popr r0
	loadfhirr r56, r56	; read the handler address
	pushl __fault_handler_central_l1
	jmpr r56		; dispatch
__fault_handler_central_l1:
	halt
	iret			; since we got the return onto
				; the stack earlier


__fault_handler_0:		; malformed bytecode
__fault_handler_1:		; heap overrun
__fault_handler_2:		; divide by zero
__fault_handler_3:		; modulo by zero
__fault_handler_4:		; invalid interrupt
__fault_handler_5:		; invalid register
__fault_handler_6:		; invalid register
__fault_handler_7:		; memory permission violation
	jmps			; just return

__fault_pban:			; print a lil banner
	popr r54		; return address
	pushr r0		; save stuff
	pushr r1
	loadlr __idt_ban, r0
	loadhr __idt_ban_len, r1
	intl 0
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

__libt_idt_data_ro_start:.word 0

__idt_msg_0:	.word 0
__idt_msg_1:	.word 0
__idt_msg_2:	.word 0
__idt_msg_3:	.word 0
__idt_msg_4:	.word 0
__idt_msg_5:	.word 0
__idt_msg_6:	.word 0
__idt_msg_7:	.word 0

__idt_msg_0_data:.word x5 "malformed bytecode"
__idt_msg_1_data:.word x3 "heap overrun"
__idt_msg_2_data:.word x4 "divide by zero"
__idt_msg_3_data:.word x4 "modulo by zero"
__idt_msg_4_data:.word x5 "invalid interrupt"
__idt_msg_5_data:.word x4 "invalid register"
__idt_msg_6_data:.word x6 "invalid double register"
__idt_msg_7_data:.word x7 "memory permission violation"

__idt_endmsg:	.word "!\n\0\0"
__idt_endmsg_len:.word 1

__idt_msg_0_len:.word 5
__idt_msg_1_len:.word 3
__idt_msg_2_len:.word 4
__idt_msg_3_len:.word 4
__idt_msg_4_len:.word 5
__idt_msg_5_len:.word 4
__idt_msg_6_len:.word 6
__idt_msg_7_len:.word 7

__idt_ban:	.word x2 "Fault: "
__idt_ban_len:	.word 2

__idt_0_msg:	.word x5 "Malformed Bytecode!\n"
__idt_0_msg_len:.word 5

__libt_idt_data_ro_end:.word 0
