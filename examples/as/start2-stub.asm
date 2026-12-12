_start_2:			; runtime setup, runs before f__init
	popr r0			; return address into _start
	popr r1			; argument count, not needed

	pushl 0			; 0 values returned
	jmpr r0			; return into _start

_start_3:			; hand-off to main, runs after f__init
	popr r0			; return address, the shutdown code in _start
	popr r1			; argument count, not needed
	popr r1			; address of f_main

	pushl 0			; 0 arguments passed to main
	pushr r0		; main returns to the shutdown code
	jmpr r1			; go to f_main
