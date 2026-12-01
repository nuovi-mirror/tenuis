f_readpc:			; bool readpc (word addr, word *buff)
	popr r0			; return address
	popr r1			; not needed; argument count known
	popr r1			; word *buff
	loadpcr	r2		; load pc
	loadrfhir r2, r1	; store pc
	pushl 1			; boolean true
	pushl 1			; 1 return argument
	jmpr r0			; return from routine
