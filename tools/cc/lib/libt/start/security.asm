__libt_init_security:		; for security stuff
				; return address left on the stack
	pushr r0
	pushr r1
	pushr r2
				; the fake IDT
	loadlr __idt_0, r0	; the IDT base
	loadlr 8, r1		; 8 words
	loadlr 9, r2		; read + staff
	memmodrrr r0, r1, r2	; protected

	loadlr __ridt_0, r0	; the real IDT
	memmodrrr r0, r1, r2	; protected

	loadlr __libt_zero, r0	; libt zero region
	loadhr __libt_zero_size, r1
	loadlr 1, r2		; read-only
	memmodrrr r0, r1, r2	; protected

	loadlr __libt_idt_data_rs_start, r0
	subllr __libt_idt_data_rs_end, __libt_idt_data_rs_start, r1
	loadlr 11, r2		; read + write + staff
	memmodrrr r0, r1, r2	; protected

	pushl __libt_init_security_uf
	jmpl __uf_init
__libt_init_security_uf:

	popr r2
	popr r1
	popr r0

	popr r54		; since we left it on the stack earlier
	dropr r54		; return from routine, now in user mode
