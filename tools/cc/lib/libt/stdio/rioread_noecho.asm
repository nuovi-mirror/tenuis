				; rioread, without echo
				; word rioread_noecho (byte *buff, word bytes);

f_rioread_noecho:
	popr r2			; return address
	popr r0			; not needed
	popr r0			; byte *buff
	popr r1			; word bytes
	intl 17			; get input
	pushr r1		; bytes read
	pushl 1			; 1 return
	jmpr r2			; return
