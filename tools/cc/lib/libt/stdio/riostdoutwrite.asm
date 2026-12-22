f_riostdoutwrite:		; bool riostdoutwrite (const byte *data, word bytes);
	popr r3			; return address
	popr r0			; not needed; known count
	popr r0			; const byte *data
	popr r1			; word bytes
	intl 5			; byte print: r0 = address, r1 = length
	pushl 1			; boolean true
	pushl 1			; 1 return
	jmpr r3			; return
