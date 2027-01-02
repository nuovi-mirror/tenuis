; one second of a quiet 440 Hz sawtooth on both channels
; needs a VM built with -DAUDIO
heap +96000
entry start

start:
	loadlr buf, r7			; write pointer
	loadlr 0, r3			; phase
	loadlr 0, r4			; frame counter

loop:
	arshiftrlr r3, 3, r5		; 1/8 of full scale
	loadrfhir r5, r7		; left
	incr r7
	loadrfhir r5, r7		; right
	incr r7
	addrlr r3, 39370534, r3		; 440 * 2^32 / 48000
	incr r4
	cmprlr r4, 48000, r6
	jmpnerl r6, loop

	loadlr buf, r0
	loadlr 96000, r1		; words, 2 per frame
	loadlr 0, r2			; format
	intl 20
	halt

.data
buf: .word 0
