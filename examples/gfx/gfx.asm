f_gfx_info:			; void gfx_info (word *out); out[0..3]
	popr r4			; return address
	popr r0			; not needed; argument count known
	popr r0			; word *out
	pushr r4
	pushr r0
	intl 15
	popr r4			; out
	loadrfhir r0, r4
	incr r4
	loadrfhir r1, r4
	incr r4
	loadrfhir r2, r4
	incr r4
	loadrfhir r3, r4
	popr r4			; return address
	pushl 0			; no return values
	jmpr r4
f_gfx_present:			; word gfx_present (word *buff)
	popr r4			; return address
	popr r0			; not needed; argument count known
	popr r0			; word *buff
	intl 16
	pushr r0
	pushl 1			; 1 return argument
	jmpr r4
