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


__fault_handler_0:
	pushl __fault_ret_1
	jmpl __fault_common
__fault_ret_1:
	loadlr __fault_l_reason, r56
	finfolr 1, r58
	pushl __fault_ret_2
	jmpl __fault_field
__fault_ret_2:
	loadlr __fault_l_opcode, r56
	finfolr 2, r58
	pushl __fault_ret_3
	jmpl __fault_field
__fault_ret_3:
	jmps			; return, then halt

__fault_handler_1:
	pushl __fault_ret_4
	jmpl __fault_common
__fault_ret_4:
	loadlr __fault_l_address, r56
	finfolr 1, r58
	pushl __fault_ret_5
	jmpl __fault_field
__fault_ret_5:
	loadlr __fault_l_access, r56
	finfolr 2, r58
	pushl __fault_ret_6
	jmpl __fault_field
__fault_ret_6:
	loadlr __fault_l_words, r56
	finfolr 3, r58
	pushl __fault_ret_7
	jmpl __fault_field
__fault_ret_7:
	jmps			; return, then halt

__fault_handler_2:
	pushl __fault_ret_8
	jmpl __fault_common
__fault_ret_8:
	jmps			; return, then halt

__fault_handler_3:
	pushl __fault_ret_9
	jmpl __fault_common
__fault_ret_9:
	jmps			; return, then halt

__fault_handler_4:
	pushl __fault_ret_10
	jmpl __fault_common
__fault_ret_10:
	loadlr __fault_l_interrupt, r56
	finfolr 1, r58
	pushl __fault_ret_11
	jmpl __fault_field
__fault_ret_11:
	loadlr __fault_l_reason, r56
	finfolr 2, r58
	pushl __fault_ret_12
	jmpl __fault_field
__fault_ret_12:
	jmps			; return, then halt

__fault_handler_5:
	pushl __fault_ret_13
	jmpl __fault_common
__fault_ret_13:
	loadlr __fault_l_register, r56
	finfolr 1, r58
	pushl __fault_ret_14
	jmpl __fault_field
__fault_ret_14:
	loadlr __fault_l_reason, r56
	finfolr 2, r58
	pushl __fault_ret_15
	jmpl __fault_field
__fault_ret_15:
	jmps			; return, then halt

__fault_handler_6:
	pushl __fault_ret_16
	jmpl __fault_common
__fault_ret_16:
	loadlr __fault_l_register, r56
	finfolr 1, r58
	pushl __fault_ret_17
	jmpl __fault_field
__fault_ret_17:
	jmps			; return, then halt

__fault_handler_7:
	pushl __fault_ret_18
	jmpl __fault_common
__fault_ret_18:
	loadlr __fault_l_address, r56
	finfolr 1, r58
	pushl __fault_ret_19
	jmpl __fault_field
__fault_ret_19:
	loadlr __fault_l_access, r56
	finfolr 2, r58
	pushl __fault_ret_20
	jmpl __fault_field
__fault_ret_20:
	loadlr __fault_l_staff, r56
	finfolr 3, r58
	pushl __fault_ret_21
	jmpl __fault_field
__fault_ret_21:
	jmps			; return, then halt

__fault_common:			; where it happened (r54) and in what mode
	loadlr __fault_l_at, r56
	addlrr 0, r54, r58
	pushl __fault_ret_22
	jmpl __fault_field
__fault_ret_22:
	loadlr __fault_l_mode, r56
	finfolr 0, r58
	pushl __fault_ret_23
	jmpl __fault_field
__fault_ret_23:
	jmps

__fault_field:			; print the label at r56, then r58 in hex
	popr r59
	pushr r0
	pushr r1
	pushr r2
	pushr r3
	pushr r4
	pushr r5
	addlrr 0, r56, r0
	loadlr 3, r1
	intl 0
	loadlr __fault_hexbuf, r1
	addrrr r1, r1, r1
	addrrr r1, r1, r1	; byte address
	loadlr __fault_digits, r3
	addrrr r3, r3, r3
	addrrr r3, r3, r3
	loadlr 16, r5
	umodrrr r58, r5, r2
	udivrrr r58, r5, r58
	bloadxrrr r3, r2, r4
	loadlr 10, r2
	bstorexrrr r4, r1, r2
	umodrrr r58, r5, r2
	udivrrr r58, r5, r58
	bloadxrrr r3, r2, r4
	loadlr 9, r2
	bstorexrrr r4, r1, r2
	umodrrr r58, r5, r2
	udivrrr r58, r5, r58
	bloadxrrr r3, r2, r4
	loadlr 8, r2
	bstorexrrr r4, r1, r2
	umodrrr r58, r5, r2
	udivrrr r58, r5, r58
	bloadxrrr r3, r2, r4
	loadlr 7, r2
	bstorexrrr r4, r1, r2
	umodrrr r58, r5, r2
	udivrrr r58, r5, r58
	bloadxrrr r3, r2, r4
	loadlr 6, r2
	bstorexrrr r4, r1, r2
	umodrrr r58, r5, r2
	udivrrr r58, r5, r58
	bloadxrrr r3, r2, r4
	loadlr 5, r2
	bstorexrrr r4, r1, r2
	umodrrr r58, r5, r2
	udivrrr r58, r5, r58
	bloadxrrr r3, r2, r4
	loadlr 4, r2
	bstorexrrr r4, r1, r2
	umodrrr r58, r5, r2
	udivrrr r58, r5, r58
	bloadxrrr r3, r2, r4
	loadlr 3, r2
	bstorexrrr r4, r1, r2
	loadlr __fault_hexbuf, r0
	loadlr 3, r1
	intl 0
	popr r5
	popr r4
	popr r3
	popr r2
	popr r1
	popr r0
	jmpr r59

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
__libt_idt_data_rs_start:.word 0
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

__fault_l_at:	.word x3 "  at        "
__fault_l_mode:	.word x3 "  mode      "
__fault_l_reason:	.word x3 "  reason    "
__fault_l_opcode:	.word x3 "  opcode    "
__fault_l_address:	.word x3 "  address   "
__fault_l_access:	.word x3 "  access    "
__fault_l_words:	.word x3 "  words     "
__fault_l_staff:	.word x3 "  staff     "
__fault_l_interrupt:	.word x3 "  interrupt "
__fault_l_register:	.word x3 "  register  "
__fault_hexbuf:	.word x3 " 0x00000000\n"
__fault_digits:	.word x4 "0123456789abcdef"

__libt_idt_data_rs_end:.word 0
