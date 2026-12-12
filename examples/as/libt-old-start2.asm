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

	pushl 0			; 0 values returned
	jmpr r0			; return into _start

_start_3:			; between f__init and main()
	popr r0			; return address, the shutdown code in _start
	popr r1			; argument count not needed
	popr r1			; main()

	pushl 0			; 0 arguments passed
	pushr r0		; main() returns to the shutdown code
	jmpr r1			; go to main()
				; save data so the monitor can restore it
__fault_save:
	loadrh r57, _m_tmp2	; free r57 to check the flag
	loadhr _m_active, r57
	fjmpnerll r57, 0, __fault_save_e	; already in the monitor, keep the copy
	loadlh 1, _m_active
	loadhr _m_tmp2, r57
	loadrh r0, _m_r0
	loadrh r1, _m_r1
	loadrh r2, _m_r2
	loadrh r3, _m_r3
	loadrh r4, _m_r4
	loadrh r5, _m_r5
	loadrh r6, _m_r6
	loadrh r7, _m_r7
	loadrh r8, _m_r8
	loadrh r9, _m_r9
	loadrh r10, _m_r10
	loadrh r11, _m_r11
	loadrh r12, _m_r12
	loadrh r13, _m_r13
	loadrh r14, _m_r14
	loadrh r15, _m_r15
	loadrh r16, _m_r16
	loadrh r17, _m_r17
	loadrh r18, _m_r18
	loadrh r19, _m_r19
	loadrh r20, _m_r20
	loadrh r21, _m_r21
	loadrh r22, _m_r22
	loadrh r23, _m_r23
	loadrh r24, _m_r24
	loadrh r25, _m_r25
	loadrh r26, _m_r26
	loadrh r27, _m_r27
	loadrh r28, _m_r28
	loadrh r29, _m_r29
	loadrh r30, _m_r30
	loadrh r31, _m_r31
	loadrh r32, _m_r32
	loadrh r33, _m_r33
	loadrh r34, _m_r34
	loadrh r35, _m_r35
	loadrh r36, _m_r36
	loadrh r37, _m_r37
	loadrh r38, _m_r38
	loadrh r39, _m_r39
	loadrh r40, _m_r40
	loadrh r41, _m_r41
	loadrh r42, _m_r42
	loadrh r43, _m_r43
	loadrh r44, _m_r44
	loadrh r45, _m_r45
	loadrh r46, _m_r46
	loadrh r47, _m_r47
	loadrh r48, _m_r48
	loadrh r49, _m_r49
	loadrh r50, _m_r50
	loadrh r51, _m_r51
	loadrh r52, _m_r52
	loadrh r53, _m_r53
	loadrh r55, _m_r55
	loadrh r56, _m_r56
	loadrh r57, _m_r57
	loadrh r58, _m_r58
	loadrh r59, _m_r59
	loadrh r60, _m_r60
	loadrh r61, _m_r61
	loadrh r62, _m_r62
	loadhr _m_tmp, r57	; the original r54
	loadrh r57, _m_r54
	loadrr r63, r57		; sp before the fault pushed its two words
	addlrr 4294967294, r57, r57
	loadrh r57, _m_r63
__fault_save_e:
	jmpr r54

				; fault handlers

__fault_handler_0:		; malformed bytecode
	loadrh r54, _m_tmp	; free r54 before anything is clobbered
	loadlr __fault_handler_0_s, r54
	jmpl __fault_save
__fault_handler_0_s:
	popr r58		; fault code
	popr r57		; faulting instruction
	pushl __fault_handler_0_ret_0
	jmpl __fault_pban	; print a lil banner
__fault_handler_0_ret_0:
	printl "malf"
	printl "orme"
	printl "d by"
	printl "teco"
	printl "de\n\0"

	jmpl __fault_halt

__fault_handler_1:		; heap overrun
	loadrh r54, _m_tmp	; free r54 before anything is clobbered
	loadlr __fault_handler_1_s, r54
	jmpl __fault_save
__fault_handler_1_s:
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
	loadrh r54, _m_tmp	; free r54 before anything is clobbered
	loadlr __fault_handler_2_s, r54
	jmpl __fault_save
__fault_handler_2_s:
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
	loadrh r54, _m_tmp	; free r54 before anything is clobbered
	loadlr __fault_handler_3_s, r54
	jmpl __fault_save
__fault_handler_3_s:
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
	loadrh r54, _m_tmp	; free r54 before anything is clobbered
	loadlr __fault_handler_4_s, r54
	jmpl __fault_save
__fault_handler_4_s:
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

__fault_handler_5:		; invalid register
	loadrh r54, _m_tmp	; free r54 before anything is clobbered
	loadlr __fault_handler_5_s, r54
	jmpl __fault_save
__fault_handler_5_s:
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

__fault_restart:		; restart the program
	printl "Rest"
	printl "arti"
	printl "ng t"
	printl "he p"
	printl "rogr"
	printl "am\n\0"

	jmpl _start

__fault_halt:			; enter the monitor
	printl "Star"
	printl "ting"
	printl " the"
	printl " mon"
	printl "itor"
	printl "\n\0\0\0"

	pushl __fault_restart	; attempt to restart the program
	pushl _m_entry		; the monitor entry
	iret			; return to the monitor entry

.data
__idt_0:	.word 0		; malformed bytecode
__idt_1:	.word 0		; heap overrun
__idt_2:	.word 0		; divide by zero
__idt_3:	.word 0		; modulo by zero
__idt_4:	.word 0		; invalid interrupt
__idt_5:	.word 0		; invalid register
__strbuff:	.word x3 0	; buffer for interrupt 2
