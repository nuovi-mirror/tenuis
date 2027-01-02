f_sonus_raw:			; word sonus_raw (word *buff, word size)
	popr r4			; return address
	popr r0			; not needed; argument count known
	popr r0			; word *buff
	popr r1			; word size
	loadlr 0, r2		; format
	intl 20
	pushr r0
	pushl 1			; 1 return argument
	jmpr r4
