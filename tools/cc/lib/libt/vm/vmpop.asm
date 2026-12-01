f_vmpop:			; bool vmpop (word *buff)
	popr r0			; return address
	popr r1			; not neededl argument count known
	popr r1			; word *buff
	popr r2			; load it
	loadrfhir r2, r1	; store it
	pushl 1			; boolean true
	pushl 1			; 1 return argument
	jmpr r0			; return from routine
