heap 256
stack 200
entry start

;	d2  = 0x3FD3333333333334	0.1 + 0.2, one ulp above 0.3
;	d5  = 0x400C000000000000	7 / 2 = 3.5
;	d6  = 0x3FF6A09E667F3BCD	sqrt(2)
;	d7  = 0x7FF8000000000000	0 / 0, the quiet NaN
;	r3  = 3				3.5 truncated toward zero
;	r10 = 1				0.1 + 0.2 is not equal to 0.3
;	r11 = 1				a NaN is not equal to itself

start:
	dwloadlld 0x3FB99999, 0x9999999A, d0	; 0.1
	dwloadlld 0x3FC99999, 0x9999999A, d1	; 0.2
	fpdwaddddd d0, d1, d2			; 0.1 + 0.2

	loadlr 0, r10
	fpdwcmpdlr d2, 0x3FD33333, 0x33333333, r0	; against 0.3
	jmperl r0, same
	loadlr 1, r10				; not equal
same:

	loadlr 7, r1
	loadlr 2, r2
	fpdwitofrd r1, d3				; signed word -> double
	fpdwitofrd r2, d4
	fpdwdivddd d3, d4, d5			; 7.0 / 2.0
	fpdwftoidr d5, r3				; double -> signed word, truncating

	fpdwsqrtld 0x40000000, 0x00000000, d6	; sqrt(2.0)

	fpdwdivlld 0, 0, 0, 0, d7			; 0.0 / 0.0 does not fault, it is a NaN
	loadlr 0, r11
	fpdwcmpddr d7, d7, r4			; a NaN compares unequal to itself
	jmpnerl r4, isnan
	jmpl done
isnan:
	loadlr 1, r11
done:
	loadlh 0, 100000			; fault on purpose to dump state
