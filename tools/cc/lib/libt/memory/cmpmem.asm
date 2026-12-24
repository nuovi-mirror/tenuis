f_cmpmem:		; bool copymem(const word *a, const word *b, word words);
	restsll 0, 4	; pull off the arguments
			; r4 = return address
			; r3 = argument count
			; r2 = const word *a
			; r1 = const word *b
			; r0 = word words
	floopeqlfhirfhirrr r2, r1, r0, r3
	pushr r3	; boolean return; 1 if equal
	pushl 1		; 1 return
	jmpr r4		; return from routine
