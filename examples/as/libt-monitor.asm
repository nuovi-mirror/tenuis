						; a port of examples/as/monitor.asm
						; which is suitable for a minimal
						; enviornment

_m_entry:					; monitor entry point
	popr r61				; return address
	loadrh r61, _m_retaddr

_m_prog:					; the real entry
	mulllr 4, _m_linebuf, r27		; typed-line buffer start (byte address)
	addlrr 255, r27, r21			; typed-line buffer end (room for NUL)
	mulllr 4, _m_funcs, r26			; function bodies (byte address)
	loadlr _m_dstack, r12			; data stack (word address, empty)
	loadlr 10, r8
	loadlr 0, r14
	loadlr 0, r10
	loadlr 0, r11
	loadlr 0, r20
	loadlr _m_cstack, r22			; call stack
	loadlr 0, r24

_m_next:
	loadlr 0, r6
	fjmpzrl r20, _m_readline
	bloadfhirr r20, r6			; replaying a line or a function body
	incr r20
	jmpl _m_got_char

_m_readline:					; collect a line of input
	printh _m_prompt
	loadrr r27, r25
_m_rl_char:
	mulllr 4, _m_scratch, r0		; byte address of the scratch word
	loadlr 1, r1
	intl 4					; read one byte (echoed)
	loadlr 0, r6
	bloadfhirr r0, r6
	fjmperll r6, 10, _m_rl_done
	fjmperll r6, 13, _m_rl_done
	fjmperll r6, 127, _m_rl_bs
	fjmperll r6, 8, _m_rl_bs
	fjmperrl r25, r21, _m_rl_char		; buffer full, drop the char
	bloadrfhir r6, r25
	incr r25
	jmpl _m_rl_char
_m_rl_bs:					; backspace handling
	fjmperrl r25, r27, _m_rl_char
	decr r25
	printh _m_erase
	jmpl _m_rl_char
_m_rl_done:					; Enter handling
	loadlr 0, r6
	bloadrfhir r6, r25
	loadrfhir r20, r22			; save r20 (0 = terminal) on the call stack
	incr r22
	loadrr r27, r20
	jmpl _m_next

_m_got_char:
	fjmpzrl r24, _m_normal
	fjmperll r6, 59, _m_endrec		; ';' ends a definition
	fjmperll r6, 0, _m_recnl		; end of a typed line while recording
	bloadrfhir r6, r23			; record the char
	incr r23
	jmpl _m_next
_m_recnl:
	loadlr 32, r6
	bloadrfhir r6, r23			; line break becomes a space in the body
	incr r23
	jmpl _m_ret
_m_endrec:
	loadlr 0, r6
	bloadrfhir r6, r23			; NUL terminator
	loadlr 0, r24
	jmpl _m_next

_m_normal:
	addlrr 4294967248, r6, r7
	cmprrr r14, r7, r9
	jmpgrl r9, _m_nondigit			; negative (signed compare) -> not a digit
	cmprrr r8, r7, r9
	jmpgrl r9, _m_digit			; 10 > r7 -> digit
_m_nondigit:
	fjmpzrl r11, _m_dispatch
	fjmperll r12, _m_dstack_end, _m_nd_full	; data stack full, drop it
	loadrfhir r10, r12			; push the finished number
	incr r12
_m_nd_full:
	loadlr 0, r10
	loadlr 0, r11

_m_dispatch:
	fjmperll r6, 43, _m_add			; +
	fjmperll r6, 45, _m_sub			; -
	fjmperll r6, 42, _m_mul			; *
	fjmperll r6, 47, _m_div			; /
	fjmperll r6, 37, _m_mod			; %
	fjmperll r6, 112, _m_print		; p
	fjmperll r6, 99, _m_dup			; c
	fjmperll r6, 115, _m_swap		; s
	fjmperll r6, 100, _m_drop		; d
	fjmperll r6, 62, _m_gt			; >
	fjmperll r6, 61, _m_eq			; =
	fjmperll r6, 58, _m_define		; :
	fjmperll r6, 106, _m_call		; j
	fjmperll r6, 122, _m_callz		; z
	fjmperll r6, 118, _m_setv		; v
	fjmperll r6, 103, _m_getv		; g
	fjmperll r6, 119, _m_poke		; w
	fjmperll r6, 114, _m_peek		; r
	fjmperll r6, 108, _m_vgoto		; l
	fjmperll r6, 35, _m_ppc			; #
	fjmperll r6, 82, _m_getr		; R
	fjmperll r6, 120, _m_dump		; x
	fjmperll r6, 91, _m_tohw		; [
	fjmperll r6, 93, _m_fromhw		; ]
	fjmperll r6, 0, _m_ret			; NUL
	fjmperll r6, 113, _m_quit		; q
	fjmperll r6, 104, _m_halt		; h
	jmpl _m_next

_m_digit:
	mullrr 10, r10, r10
	addrrr r10, r7, r10
	loadlr 1, r11
	jmpl _m_next

						; data stack helpers

_m_pop1:					; r2 = top (0 if empty), return via r13
	loadlr 0, r2
	fjmperll r12, _m_dstack, _m_pop1_e
	decr r12
	loadfhirr r12, r2
_m_pop1_e:
	jmpr r13

_m_pop2:					; r2 = top, r3 = next (0 if empty)
	loadlr 0, r2
	loadlr 0, r3
	fjmperll r12, _m_dstack, _m_pop2_e
	decr r12
	loadfhirr r12, r2
	fjmperll r12, _m_dstack, _m_pop2_e
	decr r12
	loadfhirr r12, r3
_m_pop2_e:
	jmpr r13

_m_push:					; push r2, then go to _m_next
	fjmperll r12, _m_dstack_end, _m_next	; full, drop it
	loadrfhir r2, r12
	incr r12
	jmpl _m_next
						; operations
_m_add:
	loadlr _m_add_r, r13
	jmpl _m_pop2
_m_add_r:
	addrrr r3, r2, r2
	jmpl _m_push
_m_sub:
	loadlr _m_sub_r, r13
	jmpl _m_pop2
_m_sub_r:
	subrrr r3, r2, r2
	jmpl _m_push
_m_mul:
	loadlr _m_mul_r, r13
	jmpl _m_pop2
_m_mul_r:
	mulrrr r3, r2, r2
	jmpl _m_push
_m_div:
	loadlr _m_div_r, r13
	jmpl _m_pop2
_m_div_r:
	divrrr r3, r2, r2
	jmpl _m_push
_m_mod:
	loadlr _m_mod_r, r13
	jmpl _m_pop2
_m_mod_r:
	modrrr r3, r2, r2
	jmpl _m_push
_m_dup:
	loadlr _m_dup_r, r13
	jmpl _m_pop1
_m_dup_r:
	loadrfhir r2, r12	; the pop freed a slot
	incr r12
	jmpl _m_push
_m_swap:
	loadlr _m_swap_r, r13
	jmpl _m_pop2
_m_swap_r:
	loadrfhir r2, r12	; the pops freed the slots
	incr r12
	loadrr r3, r2
	jmpl _m_push
_m_drop:
	loadlr _m_next, r13
	jmpl _m_pop1
_m_ppc:
	loadpcr r2
	jmpl _m_push
_m_gt:
	loadlr _m_gt_r, r13
	jmpl _m_pop2
_m_gt_r:
	cmprrr r3, r2, r4
	jmpgrl r4, _m_push0
	loadlr 1, r2
	jmpl _m_push
_m_eq:
	loadlr _m_eq_r, r13
	jmpl _m_pop2
_m_eq_r:
	cmprrr r3, r2, r4
	jmperl r4, _m_push0
	loadlr 1, r2
	jmpl _m_push
_m_push0:
	loadlr 0, r2
	jmpl _m_push

_m_tohw:			; [ -> pop the data stack, push onto the hardware stack
	loadlr _m_tohw_r, r13
	jmpl _m_pop1
_m_tohw_r:
	pushr r2
	jmpl _m_next
_m_fromhw:			; ] -> pop the hardware stack, push onto the data stack
	popr r2
	jmpl _m_push

_m_setv:			; addr value v -> cell[addr] = value
	loadlr _m_setv_r, r13
	jmpl _m_pop2
_m_setv_r:			; r2 = value, r3 = addr
	andlrr 63, r3, r3	; 64 cells
	addlrr _m_vars, r3, r3
	loadrfhir r2, r3
	jmpl _m_next
_m_getv:			; addr g -> push cell[addr]
	loadlr _m_getv_r, r13
	jmpl _m_pop1
_m_getv_r:
	andlrr 63, r2, r3	; 64 cells
	addlrr _m_vars, r3, r3
	loadfhirr r3, r2
	jmpl _m_push
_m_poke:			; data addr w -> VM word [addr] = data
	loadlr _m_poke_r, r13
	jmpl _m_pop2
_m_poke_r:			; r2 = addr, r3 = data
	loadrfhir r3, r2
	jmpl _m_next
_m_peek:			; addr r -> push VM word [addr]
	loadlr _m_peek_r, r13
	jmpl _m_pop1
_m_peek_r:
	loadfhirr r2, r3
	loadrr r3, r2
	jmpl _m_push

_m_define:			; N :  -> start recording into function N
	loadlr _m_define_r, r13
	jmpl _m_pop1
_m_define_r:
	andlrr 7, r2, r2	; 8 function slots
	mullrr 128, r2, r23
	addrrr r23, r26, r23
	loadlr 1, r24
	jmpl _m_next
_m_vgoto:
	loadlr _m_vgoto_r, r13
	jmpl _m_pop1
_m_vgoto_r:
	jmpr r2
	jmpl _m_next		; just incase we somehow end up back here
_m_callz:			; func cond z -> call func if cond == 0
	loadlr _m_callz_r, r13
	jmpl _m_pop2
_m_callz_r:			; r2 = cond, r3 = func
	fjmpnerll r2, 0, _m_next
	loadrr r3, r2
	jmpl _m_docall
_m_call:			; N j
	loadlr _m_docall, r13
	jmpl _m_pop1
_m_docall:			; r2 = function number
	loadrfhir r20, r22	; save return pointer on the call stack
	incr r22
	andlrr 7, r2, r2	; 8 function slots
	mullrr 128, r2, r20
	addrrr r20, r26, r20
	jmpl _m_next
_m_ret:
	decr r22
	loadfhirr r22, r20
	jmpl _m_next
_m_print:
	loadlr _m_print_r, r13
	jmpl _m_pop1
_m_print_r:
	loadrr r2, r0
	loadlr _m_print_n, r13
	jmpl _m_pnum
_m_print_n:
	printh _m_nl
	jmpl _m_next

_m_pnum:			; print r0 as a number, return via r13
	loadlh 0, _m_nbuf
	loadlh 0, _m_nbuf1
	loadlr _m_nbuf, r1
	loadlr 4, r2
	intl 2
	loadrr r0, r1
	loadlr _m_nbuf, r0
	intl 0
	jmpr r13

_m_getr:			; N R -> push saved rN
	loadlr _m_getr_r, r13
	jmpl _m_pop1
_m_getr_r:
	andlrr 63, r2, r3	; 64 registers
	addlrr _m_r0, r3, r3
	loadfhirr r3, r2
	jmpl _m_push

_m_dump:			; x -> print every saved register
	loadlr 0, r3		; register number
_m_dump_l:
	printl "r\0\0\0"
	loadrr r3, r0
	loadlr _m_dump_1, r13
	jmpl _m_pnum
_m_dump_1:
	printl " = \0"
	addlrr _m_r0, r3, r4
	loadfhirr r4, r0
	loadlr _m_dump_2, r13
	jmpl _m_pnum
_m_dump_2:
	printh _m_nl
	incr r3
	fjmpnerll r3, 64, _m_dump_l
	jmpl _m_next
_m_quit:			; return from the monitor
	loadlh 0, _m_active	; next fault takes a fresh copy
				; restore r0-r60 from the slots,
	loadhr _m_r0, r0
	loadhr _m_r1, r1
	loadhr _m_r2, r2
	loadhr _m_r3, r3
	loadhr _m_r4, r4
	loadhr _m_r5, r5
	loadhr _m_r6, r6
	loadhr _m_r7, r7
	loadhr _m_r8, r8
	loadhr _m_r9, r9
	loadhr _m_r10, r10
	loadhr _m_r11, r11
	loadhr _m_r12, r12
	loadhr _m_r13, r13
	loadhr _m_r14, r14
	loadhr _m_r15, r15
	loadhr _m_r16, r16
	loadhr _m_r17, r17
	loadhr _m_r18, r18
	loadhr _m_r19, r19
	loadhr _m_r20, r20
	loadhr _m_r21, r21
	loadhr _m_r22, r22
	loadhr _m_r23, r23
	loadhr _m_r24, r24
	loadhr _m_r25, r25
	loadhr _m_r26, r26
	loadhr _m_r27, r27
	loadhr _m_r28, r28
	loadhr _m_r29, r29
	loadhr _m_r30, r30
	loadhr _m_r31, r31
	loadhr _m_r32, r32
	loadhr _m_r33, r33
	loadhr _m_r34, r34
	loadhr _m_r35, r35
	loadhr _m_r36, r36
	loadhr _m_r37, r37
	loadhr _m_r38, r38
	loadhr _m_r39, r39
	loadhr _m_r40, r40
	loadhr _m_r41, r41
	loadhr _m_r42, r42
	loadhr _m_r43, r43
	loadhr _m_r44, r44
	loadhr _m_r45, r45
	loadhr _m_r46, r46
	loadhr _m_r47, r47
	loadhr _m_r48, r48
	loadhr _m_r49, r49
	loadhr _m_r50, r50
	loadhr _m_r51, r51
	loadhr _m_r52, r52
	loadhr _m_r53, r53
	loadhr _m_r54, r54
	loadhr _m_r55, r55
	loadhr _m_r56, r56
	loadhr _m_r57, r57
	loadhr _m_r58, r58
	loadhr _m_r59, r59
	loadhr _m_r60, r60
	loadhr _m_retaddr, r61

	jmpr r61		; return from the monitor

_m_halt:			; halt the processor
	halt			; thats it

.data
_m_prompt: 	.word "> \0\0"
_m_nl:		.word "\n\0\0\0"
_m_erase:	.word 136316928	; backspace, space, backspace
_m_nbuf:	.word 0
_m_nbuf1:	.word x3 0
_m_scratch:	.word 0		; byte read by interrupt 4
_m_dstack:	.word x64 0	; data stack
_m_dstack_end:	.word 0		; one past the data stack (unused)
_m_cstack:	.word x32 0	; monitor call stack
_m_vars:	.word x64 0	; v/g cells
_m_linebuf:	.word x64 0	; 256 byte typed-line buffer
_m_funcs:	.word x256 0	; 8 functions, 128 bytes each
_m_retaddr:	.word 0		; where 'q' returns to
_m_tmp:		.word 0		; r54 while __fault_save runs
_m_tmp2:	.word 0		; r57 while the flag is checked
_m_active:	.word 0		; 1 while a register copy is held
_m_r0:	.word 0			; saved registers, must stay consecutive
_m_r1:	.word 0
_m_r2:	.word 0
_m_r3:	.word 0
_m_r4:	.word 0
_m_r5:	.word 0
_m_r6:	.word 0
_m_r7:	.word 0
_m_r8:	.word 0
_m_r9:	.word 0
_m_r10:	.word 0
_m_r11:	.word 0
_m_r12:	.word 0
_m_r13:	.word 0
_m_r14:	.word 0
_m_r15:	.word 0
_m_r16:	.word 0
_m_r17:	.word 0
_m_r18:	.word 0
_m_r19:	.word 0
_m_r20:	.word 0
_m_r21:	.word 0
_m_r22:	.word 0
_m_r23:	.word 0
_m_r24:	.word 0
_m_r25:	.word 0
_m_r26:	.word 0
_m_r27:	.word 0
_m_r28:	.word 0
_m_r29:	.word 0
_m_r30:	.word 0
_m_r31:	.word 0
_m_r32:	.word 0
_m_r33:	.word 0
_m_r34:	.word 0
_m_r35:	.word 0
_m_r36:	.word 0
_m_r37:	.word 0
_m_r38:	.word 0
_m_r39:	.word 0
_m_r40:	.word 0
_m_r41:	.word 0
_m_r42:	.word 0
_m_r43:	.word 0
_m_r44:	.word 0
_m_r45:	.word 0
_m_r46:	.word 0
_m_r47:	.word 0
_m_r48:	.word 0
_m_r49:	.word 0
_m_r50:	.word 0
_m_r51:	.word 0
_m_r52:	.word 0
_m_r53:	.word 0
_m_r54:	.word 0
_m_r55:	.word 0
_m_r56:	.word 0
_m_r57:	.word 0
_m_r58:	.word 0
_m_r59:	.word 0
_m_r60:	.word 0
_m_r61:	.word 0
_m_r62:	.word 0
_m_r63:	.word 0
