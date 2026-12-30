f_uepoch:		; unsigned dword uepoch (void);
	popr r0		; not needed
	popr r2		; return address
			; context restore instruction not used
			; here to save a register
	intl 19		; get the UNIX epoch time, r0 high r1 low
	pushl 2		; 2 words returned
	pushr r1	; low word first, so the caller sees the high first
	pushr r0	; the high word next
			; we have returned a double word
	jmpr r2		; return to the caller
