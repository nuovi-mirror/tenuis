f_vmpush:			; bool vmpush (word data)
	popr r0			; return address
	popr r1			; not neededl argument count known
	popr r1			; data to push
	pushr r1		; push it
	pushl 1			; boolean true
	pushl 1			; 1 return argument
	jmpr r0			; return from routine
