f_uepoch:		; unsigned dword uepoch (word type);
	popr r2		; return address
	popr r0		; not needed
	popr r0		; word type
			; context restore instruction not used
			; here to save a register
	intl 19		; get the UNIX epoch time, r0 high r1 low
	pushr r1	; low word first, so the caller sees the high first
	pushr r0	; the high word next
			; we have returned a double word
	pushl 2		; 2 words returned
	jmpr r2		; return to the caller
