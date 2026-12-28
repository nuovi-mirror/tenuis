f_copymemb_mask:	; bool copymemb_mask(const byte *src, byte *dst, byte key, word bytes);
	restsll 0, 5	; pull off the arguments
			; r5 = return address
			; r4 = argument count
			; r3 = const byte *src
			; r2 = byte *dst
			; r1 = byte key
			; r0 = word bytes
	fbloopcopymask r3, r2, r1, r0
	pushl 1		; boolean true
	pushl 1		; 1 return
	jmpr r5		; return from routine
