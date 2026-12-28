f_setmem_key:		; bool setmem_key(word *dst, word value, word key, word words);
	restsll 0, 5	; pull off the arguments
			; r5 = return address
			; r4 = argument count
			; r3 = word *dst
			; r2 = word value
			; r1 = word key
			; r0 = word words
	floopfillkey r2, r3, r1, r0
	pushl 1		; boolean true
	pushl 1		; 1 return
	jmpr r5		; return from routine
