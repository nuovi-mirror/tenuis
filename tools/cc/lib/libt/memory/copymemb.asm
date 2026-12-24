f_copymemb:		; bool copymemb(const byte *src, byte *dst, word bytes);
	restsll 0, 4	; pull off the arguments
			; r4 = return address
			; r3 = argument count
			; r2 = const byte *src
			; r1 = byte *dst
			; r0 = word bytes
			; r4 = return address
	floopbcopyfhirfhirr r2, r1, r0
	pushl 1		; boolean true
	pushl 1		; 1 return
	jmpr r4		; return from routine
