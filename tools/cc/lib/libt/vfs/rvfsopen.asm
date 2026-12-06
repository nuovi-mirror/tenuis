f_rvfsopen:			; word, word rvfsopen (const byte *path, word pathlen, word flags);
	popr r3			; return address
	popr r0			; not needed; known count
	popr r0			; const byte *path
	popr r1			; word pathlen
	popr r2			; word flags
	intl 7			; open the file
	pushr r1		; vfd
	pushr r0		; status
	pushl 2			; 2 returns
	jmpr r3			; return
