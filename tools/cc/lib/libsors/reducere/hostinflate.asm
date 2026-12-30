f_inflateopen:		; word inflateopen (word format);
	popr r4		; return address
	popr r0		; not needed; argument count known
	popr r1		; word format
	loadlr 0, r0
	intl 18
	pushr r0	; handle or error
	pushl 1		; 1 return
	jmpr r4

f_inflatepush:		; word inflatepush (word handle, inflatestream *s);
	popr r4		; return address
	popr r0		; not needed; argument count known
	popr r1		; word handle
	popr r2		; inflatestream *s
	loadlr 1, r0
	intl 18
	pushr r0	; status
	pushl 1		; 1 return
	jmpr r4

f_inflateclose:		; word inflateclose (word handle);
	popr r4		; return address
	popr r0		; not needed; argument count known
	popr r1		; word handle
	loadlr 2, r0
	intl 18
	pushr r0
	pushl 1		; 1 return
	jmpr r4
