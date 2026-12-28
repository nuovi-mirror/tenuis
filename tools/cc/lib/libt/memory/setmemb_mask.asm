f_setmemb_mask:		; bool setmemb_mask(byte *dst, byte value, const byte *mask, word bytes);
	restsll 0, 5	; pull off the arguments
			; r5 = return address
			; r4 = argument count
			; r3 = byte *dst
			; r2 = byte value
			; r1 = const byte *mask
			; r0 = word bytes
	fbloopfillmask r2, r3, r1, r0
	pushl 1		; boolean true
	pushl 1		; 1 return
	jmpr r5		; return from routine
