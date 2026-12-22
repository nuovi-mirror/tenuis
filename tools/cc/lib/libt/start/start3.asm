_start_3:			; between f__init and main()
	popr r3			; return address, the shutdown code in _start
	popr r4			; argument count not needed
	popr r4			; main()

	loadlr 0, r5		; argc
	loadlr __libt_argbuf, r6	; next free word
	loadlr 1024, r7		; words left
__start_3_args:
	loadrr r5, r0
	loadrr r6, r1
	loadrr r7, r2
	intl 12			; get argument r0
	fjmperll r0, 4294967295, __start_3_done
	fjmperll r5, 64, __start_3_toobig
	cmprrr r7, r0, r8
	jmpgerl r8, __start_3_fits
	jmpl __start_3_toobig
__start_3_fits:
	addrrr r6, r6, r8	; byte address = word address * 4
	addrrr r8, r8, r8
	addlrr __libt_argv, r5, r9
	loadrfhir r8, r9	; argv[argc]
	addrrr r6, r0, r6
	subrrr r7, r0, r7
	addlrr 1, r5, r5
	jmpl __start_3_args
__start_3_toobig:
	loadlr __libt_args_err, r0
	loadlr 8, r1
	intl 0
	halt
__start_3_done:
	addlrr __libt_argv, r5, r9
	loadlr 0, r8
	loadrfhir r8, r9	; argv ends with null

	pushl __libt_argv	; argument 2: argv
	pushr r5		; argument 1: argc
	pushl 2			; argument count
	pushr r3		; main() returns to the shutdown code
	jmpr r4			; go into the program entry, main()
