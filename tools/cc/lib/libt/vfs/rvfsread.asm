f_rvfsread:			; word, word rvfsread (word vfd, byte *buff, word bytes, word offseth, word offsetl);
	popr r6			; return address
	popr r0			; not needed; known count
	popr r0			; word vfd
	popr r1			; byte *buff
	popr r3			; word bytes
	popr r4			; word offseth; high half
	popr r5			; word offsetl; low half
	loadlr 0, r2		; byte memory can only access 4GB
	intl 8			; read from the file
	pushr r1		; bytes read
	pushr r0		; status
	pushl 2			; 2 returns
	jmpr r6			; return
