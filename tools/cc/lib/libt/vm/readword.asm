f_readword:			; bool readword (word addr, word *buff)
	popr r0			; return address
	popr r1			; not needed; argument count known
	popr r1			; word addr
	popr r2			; word *buff
	loadfhirr r1, r3	; load the word
	loadrfhir r3, r2	; store the word
				; we cant do real memory to memory on
				; two indirects like this
	pushl 1			; boolean true
	pushl 1			; 1 return argument
	jmpr r0			; return from routine
