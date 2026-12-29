f_fpsqrt:			; double fpsqrt (double x)
	popr r0			; return address
	popr r1			; not needed
	popr r2			; x, high word
	popr r3			; x, low word
	dwloadrrd r2, r3, d0	; into a double register
	fpdwsqrtdd d0, d1	; correctly rounded, NaN for negatives
	dwloaddrr d1, r4, r5	; back into two words
	pushr r5		; low word
	pushr r4		; high word
	pushl 2			; 2 return words
	jmpr r0			; return
