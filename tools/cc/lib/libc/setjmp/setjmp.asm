; setjmp/longjmp. see setjmp.h for limitations
f_setjmp:			; word setjmp (jmp_buf *env)
	popr r0
	popr r1
	popr r1
	loadrfhir r0, r1
	addlrr 1, r1, r1
	loadrfhir r63, r1
	pushl 0
	pushl 1
	jmpr r0

f_longjmp:			; void longjmp (jmp_buf *env, word val)
	popr r0
	popr r0
	popr r1
	popr r2
	fjmpzrl r2, longjmp_one

longjmp_go:
	loadfhirr r1, r0
	addlrr 1, r1, r1
	loadfhirr r1, r63
	pushr r2
	pushl 1
	jmpr r0

longjmp_one:
	loadlr 1, r2
	jmpl longjmp_go
