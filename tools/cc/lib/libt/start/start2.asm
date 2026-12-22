_start_2:			; first routine run by _start, before f__init
	popr r0			; return address into _start
	poph __libt_garbage	; argument count not needed

	pushl __libt_init_idt	; set up the IDT
	jmps
				; security stuff
	pushl __libt_init_security
	jmps

	jmpr r0			; return to _start
