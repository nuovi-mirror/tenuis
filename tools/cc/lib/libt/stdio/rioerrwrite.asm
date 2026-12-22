f_rioerrwrite:			; bool rioerrwrite (const byte *data, word bytes);
	popr r3			; return address
	popr r0			; not needed; known count
	popr r0			; byte *buff
	popr r1			; word bytes
	intl 13			; byte print to stderr: r0 = address, r1 = length
	pushl 1			; boolean true
	pushl 1			; 1 return
	jmpr r3			; return
