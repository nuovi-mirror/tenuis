f_vmexitr:			; void vmexitr (const struct tresult *results, word count);
	popr r3			; return address, never used
	popr r0			; not needed; known count
	popr r0			; results
	popr r1			; count
	intl 14			; hand back and halt
