f_rvfswrite:			; word, word rvfswrite (word vfd, const byte *buff, word sizeh, word sizel, word offseth, word offsetl);
	popr r6			; return address
	popr r0			; not needed; known count
	popr r0			; word vfd
	popr r1			; const byte *buff
	popr r2			; word sizeh; high half
	popr r3			; word sizel; low half
	popr r4			; word offseth; high half
	popr r5			; word offsetl; low half
	intl 9			; write to the file
	pushr r1		; bytes written
	pushr r0		; status
	pushl 2			; 2 returns
	jmpr r6			; return
