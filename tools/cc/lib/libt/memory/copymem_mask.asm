f_copymem_mask:		; bool copymem_mask(const word *src, word *dst, word key, word words);
	restsll 0, 5	; pull off the arguments
			; r5 = return address
			; r4 = argument count
			; r3 = const word *src
			; r2 = word *dst
			; r1 = word key
			; r0 = word words
	floopcopymask r3, r2, r1, r0
	pushl 1		; boolean true
	pushl 1		; 1 return
	jmpr r5		; return from routine
