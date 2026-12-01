f_writeword:			; bool writeword (word addr, word data)
	popr r0			; return address
	popr r1			; not needed; argument count known
	popr r1			; word addr
	popr r2			; word data
	loadrfhir r1, r2	; write the word
	pushl 1			; boolean true
	pushl 1			; 1 return argument
	jmpr r0			; return from routine
