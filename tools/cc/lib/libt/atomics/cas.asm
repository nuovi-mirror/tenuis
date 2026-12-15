f_atomic_cas:		; word atomic_cas (word *p, word expect, word desire);
	popr r0		; return
	popr r1		; not needed
	popr r1		; word *p
	popr r2		; word expect
	popr r3		; word desire
	casrrr r1, r2, r3
	pushr r2	; old value
	pushl 1		; 1 return
	jmpr r0		; return
