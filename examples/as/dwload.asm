heap 256
stack 200
entry start

start:
	dwloadlld 0x01234567, 0x89ABCDEF, d0	; literal -> d0
	dwloaddh d0, buf			; d0 -> buf (hi), buf2 (lo)
	loadhr buf, r0				; r0 = 01234567 (high word first)
	loadhr buf2, r1				; r1 = 89ABCDEF
	dwloadhd buf, d1			; memory -> d1
	dwloaddd d1, d2				; d1 -> d2

	dwloadhh w0, w1				; overlapping copy must act like memmove
	loadhr w1, r2				; r2 = 11
	loadhr w2, r3				; r3 = 22 (forward word copy would give 11)

	dwloadllh 0xDEADBEEF, 0xCAFEF00D, lit	; literal -> memory
	loadhr lit, r4				; DEADBEEF
	loadhr lit2, r5				; CAFEF00D

	loadlr buf, r6
	dwloadfhird r6, d3			; memory at address in r6 -> d3
	loadlr dst, r7
	dwloaddfhir d3, r7			; d3 -> memory at address in r7
	loadhr dst, r8				; 01234567
	loadhr dst2, r9				; 89ABCDEF

	dwloadlld 0xFFFFFFFF, 0xFFFFFFFF, d15	; top register, all bits set
	loadlh 0, 100000			; fault on purpose to dump state

.data
buf:	.word 0
buf2:	.word 0
w0:	.word 0x11
w1:	.word 0x22
w2:	.word 0x33
lit:	.word 0
lit2:	.word 0
dst:	.word 0
dst2:	.word 0
