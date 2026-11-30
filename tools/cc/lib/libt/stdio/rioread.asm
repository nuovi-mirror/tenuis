				; rioread thing
				; bool rioread (byte *buff, word bytes);

f_rioread:
	popr r2			; return address
	popr r0			; not needed
	popr r0			; byte *buff
	popr r1			; word bytes
	intl 4			; get input
	pushl 1			; boolean true
	pushl 1			; 1 return
	jmpr r2			; return
