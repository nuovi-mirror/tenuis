				; small guest program using the other
				; loader example
heap 128
stack 96
entry start

start:
	loadlr msg, r0		; a hardcoded address, never relocated
	mullrr 4, r0, r0	; word address -> byte address
	loadlr 25, r1
	intl 5
	halt

.data
msg:	.word 1214606444	; 'Hello from address zero!'
	.word 1864394354
	.word 1869422689
	.word 1684304485
	.word 1936924794
	.word 1701998369
	.word 167772160
