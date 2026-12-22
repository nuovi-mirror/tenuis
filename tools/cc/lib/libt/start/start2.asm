_start_2:			; first routine run by _start, before f__init
	popr r0			; return address into _start
	poph __libt_garbage	; argument count not needed

	pushr r0		; keep the return address on the stack
	pushl __start_2_l0
	jmpl __libt_init_idt
__start_2_l0:
	pushl __start_2_l1
	jmpl __libt_init_security
__start_2_l1:
	popr r0
	pushl 0			; 0 values returned
	jmpr r0			; return to _start
