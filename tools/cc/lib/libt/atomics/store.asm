f_atomic_store:			; void atomic_store (word *p, word value);
	popr r0			; return
	popr r1			; not needed
	popr r1			; word *p
	popr r2			; word value
	astorerr r2, r1		; swapped
	pushl 0			; no returns
	jmpr r0			; return
