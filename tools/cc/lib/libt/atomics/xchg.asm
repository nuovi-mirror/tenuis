f_atomic_xchg:			; word atomic_xchg (word *p, word value)
	popr r0			; return address
	popr r1			; not needed
	popr r1			; word *p
	popr r2			; word value
	xchgrrr r1, r2, r3
	pushr r3		; the old value
	pushl 1			; 1 return
	jmpr r0			; return
