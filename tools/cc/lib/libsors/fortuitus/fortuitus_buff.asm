f_fortuitus_buff:	; bool fortuitus_buff (unsigned word *buff, word words);
	popr r2		; return address
	popr r0		; not needed; count known
	popr r0		; word *buff
	popr r1		; word words
	intl 1		; generate random data
	pushl 1		; boolean true
	pushl 1		; 1 return
	jmpr r2		; return from routine
