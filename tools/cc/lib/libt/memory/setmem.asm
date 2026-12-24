f_setmem:		; bool setmem(word *dst, word value, word words);
	restsll 0, 4	; pull off the arguments
			; r4 = return address
			; r3 = argument count
			; r2 = word *dst
			; r1 = word value
			; r0 = word words
	floopfillrfhirr r1, r2, r0
	pushl 1		; boolean true
	pushl 1		; 1 return
	jmpr r4		; return from routine
