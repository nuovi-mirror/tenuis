f_setmemb:		; bool setmemb(byte *dst, word value, word bytes);
	restsll 0, 4	; pull off the arguments
			; r4 = return address
			; r3 = argument count
			; r2 = byte *dst
			; r1 = word value
			; r0 = word bytes
	floopbfillrfhirr r1, r2, r0
	pushl 1		; boolean true
	pushl 1		; 1 return
	jmpr r4		; return from routine
