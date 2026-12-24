f_copymem:		; bool copymem(const word *src, word *dst, word words);
	restsll 0, 4	; pull off the arguments
			; r4 = return address
			; r3 = argument count
			; r2 = const word *src
			; r1 = word *dst
			; r0 = word words
	floopcopyfhirfhirr r2, r1, r0
	pushl 1		; boolean true
	pushl 1		; 1 return
	jmpr r4		; return from routine
