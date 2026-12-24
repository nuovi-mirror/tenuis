f_cmpmemb:		; bool copymemb(const byte *a, const byte *b, word bytes);
	restsll 0, 4	; pull off the arguments
			; r4 = return address
			; r3 = argument count
			; r2 = const byte *a
			; r1 = const byte *b
			; r0 = word bytes
	floopbeqlfhirfhirrr r2, r1, r0, r3
	pushr r3	; boolean return; 1 if equal
	pushl 1		; 1 return
	jmpr r4		; return from routine
