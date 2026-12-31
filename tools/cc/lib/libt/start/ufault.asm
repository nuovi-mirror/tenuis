; user fault handlers. syscalls are intl 255 (no VM handler, so it faults)
; r0 = 1969619001 register (r1 code, r2 fn), 1969619002 return (r1 action),
; 1969619003 clear

f_fset:				; bool fset (word code, ffn fn)
	popr r3			; return address
	popr r0			; argument count
	popr r1			; code
	popr r2			; fn
	loadlr 1969619001, r0
	intl 255		; status comes back in r0
	pushr r0
	pushl 1
	jmpr r3

f_fnoret:			; void fnoret (void)
	popr r3
	popr r0
	loadlr 1969619003, r0
	intl 255
	pushl 0
	jmpr r3

__uf_entry:			; every fault; stack top first: code, pc
	savehlll 0, 63, __uf_scratch	; nothing clobbered yet
	loadfhirr r63, r54	; code
	finfolr 0, r55		; mode that faulted
	fjmpzrl r55, __uf_default
	fjmpnerll r54, 4, __uf_fault
	finfolr 2, r55
	fjmpnerll r55, 255, __uf_fault
	fjmperll r0, 1969619001, __uf_sys_register
	fjmperll r0, 1969619002, __uf_sys_return
	fjmperll r0, 1969619003, __uf_sys_clear

__uf_fault:
	loadhr __uf_busy, r55
	fjmpnerll r55, 0, __uf_default
	addlrr __uf_table, r54, r56
	loadfhirr r56, r57	; handler
	fjmpzrl r57, __uf_default
	loadlh 1, __uf_busy
	resthlll 0, 61, __uf_scratch
	savehlll 0, 61, __uf_frame
	dwsavehlll 0, 15, __uf_dframe
	loadhr __uf_scratch_sp, r54
	subrlr r54, 2, r54	; sp before the fault
	loadrh r54, __uf_sp
	addlrr __uf_table, r0, r0	; r0 is scratch from here
	loadfhirr r63, r0	; code
	addlrr __uf_table, r0, r7
	loadfhirr r7, r7	; handler
	finfolr 0, r2		; mode
	finfolr 1, r3		; next instruction
	loadrh r3, __uf_next	; kept, the return syscall overwrites finfo
	finfolr 2, r4
	finfolr 3, r5
	finfolr 4, r6
	popr r0			; code
	popr r1			; pc
	loadrh r1, __uf_pc
	pushl __uf_tramp
	iret			; to user mode, fault state cleared

__uf_tramp:			; user mode
	pushr r6
	pushr r5
	pushr r4
	pushr r3
	pushr r2
	pushr r1
	pushr r0
	pushl 7
	pushl __uf_back
	jmpr r7
__uf_back:
	popr r1			; return count
	popr r1			; action
	loadlr 1969619002, r0
	intl 255
	halt			; not reached

__uf_sys_register:
	loadlr 0, r55		; status
	loadlr 8, r56
	ucmprrr r1, r56, r57
	jmpgerl r57, __uf_sys_done
	addlrr __uf_table, r1, r56
	loadrfhir r2, r56
	loadlr 1, r55
	jmpl __uf_sys_done

__uf_sys_clear:
	loadlh 0, __uf_busy
	loadlr 0, r55

__uf_sys_done:			; r55 = result; resume after the intl
	loadrh r55, __uf_scratch
	popr r54		; code
	popr r54		; pc
	addlrr 2, r54, r54
	pushr r54
	resthlll 0, 61, __uf_scratch
	iret

__uf_sys_return:
	loadhr __uf_busy, r55
	fjmpzrl r55, __uf_default	; nothing to return from
	loadlh 0, __uf_busy
	fjmperll r1, 2, __uf_skip
	fjmpnerll r1, 1, __uf_abort
	dwresthlll 0, 15, __uf_dframe
	resthlll 0, 61, __uf_frame
	resthlll 63, 63, __uf_sp
	pushh __uf_pc
	iret			; retry the faulting instruction

__uf_skip:
	loadhr __uf_next, r0
	fjmpzrl r0, __uf_abort	; length unknown
	dwresthlll 0, 15, __uf_dframe
	resthlll 0, 61, __uf_frame
	resthlll 63, 63, __uf_sp
	pushh __uf_next
	iret

__uf_abort:
	loadlr __uf_msg, r0
	loadlr 7, r1
	intl 0
	halt

__uf_default:			; libt's usual report, registers as they were
	resthlll 0, 61, __uf_scratch
	jmpl __fault_handler_central

__uf_init:			; staff mode; return address on the stack
	pushr r0
	pushr r1
	pushr r2
	loadlr __uf_data_start, r0
	subllr __uf_data_end, __uf_data_start, r1
	loadlr 11, r2		; read + write + staff
	memmodrrr r0, r1, r2
	popr r2
	popr r1
	popr r0
	jmps

.data
__uf_data_start:	.word 0
__uf_table:		.word x8 0
__uf_busy:		.word 0
__uf_pc:		.word 0
__uf_next:		.word 0
__uf_sp:		.word 0
__uf_scratch:		.word x63 0
__uf_scratch_sp:	.word 0
__uf_frame:		.word x62 0
__uf_dframe:		.word x32 0
__uf_msg:		.word x7 "libt: fault handler aborted\n"
__uf_data_end:		.word 0
