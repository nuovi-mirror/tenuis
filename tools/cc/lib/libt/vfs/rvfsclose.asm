f_rvfsclose:			; word rvfsclose (word vfd);
	popr r3			; return address
	popr r0			; not needed; known count
	popr r0			; word vfd
	intl 10			; close the file
	pushr r0		; status
	pushl 1			; 1 return
	jmpr r3			; return
