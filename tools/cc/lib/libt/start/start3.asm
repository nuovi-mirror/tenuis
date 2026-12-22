_start_3:			; between f__init and main()
	popr r0			; return address, the shutdown code in _start
	popr r1			; argument count not needed
	popr r1			; main()

	pushl 0			; 0 arguments passed
	pushr r0		; main() returns to the shutdown code
	jmpr r1			; go into the program entry, main()
