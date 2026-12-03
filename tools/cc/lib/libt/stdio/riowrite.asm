f_riowrite:			; bool riowrite (byte *buff, word bytes);
	popr r3			; return address
	popr r0			; not needed; known count
	popr r0			; byte *buff
	popr r1			; word bytes
	intl 5			; write the data to stdout
	pushl 1			; boolean true
	pushl 1			; 1 return
	jmpr r3			; return
