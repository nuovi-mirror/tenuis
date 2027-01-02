f_sonus_raw:			; word, word sonus_raw (word *buff, word size, word mode)
	popr r4			; return address
	popr r0			; not needed; argument count known
	popr r0			; word *buff
	popr r1			; word size
	popr r2			; word mode
	intl 20
	pushr r1		; second return: ms, for drain
	pushr r0		; first return: status
	pushl 2			; 2 return arguments
	jmpr r4
