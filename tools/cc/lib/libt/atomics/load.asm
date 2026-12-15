f_atomic_load:			; word atomic_load (word *p);
	popr r0			; return
	popr r1			; not needed
	popr r1			; word *p
	aloadrr r1, r2
	pushr r2		; the return
	pushl 1			; 1 return
	jmpr r0			; return
