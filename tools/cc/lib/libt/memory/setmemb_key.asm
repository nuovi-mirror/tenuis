f_setmemb_key:		; bool setmemb_key(byte *dst, byte value, byte key, word bytes);
	restsll 0, 5	; pull off the arguments
			; r5 = return address
			; r4 = argument count
			; r3 = byte *dst
			; r2 = byte value
			; r1 = byte key
			; r0 = word bytes
	fbloopfillkey r2, r3, r1, r0
	pushl 1		; boolean true
	pushl 1		; 1 return
	jmpr r5		; return from routine
