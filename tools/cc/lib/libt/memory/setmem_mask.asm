f_setmem_mask:		; bool setmem_mask(word *dst, word value, const word *mask, word words);
	restsll 0, 5	; pull off the arguments
			; r5 = return address
			; r4 = argument count
			; r3 = word *dst
			; r2 = word value
			; r1 = const word *mask
			; r0 = word words
	floopfillmask r2, r3, r1, r0
	pushl 1		; boolean true
	pushl 1		; 1 return
	jmpr r5		; return from routine
