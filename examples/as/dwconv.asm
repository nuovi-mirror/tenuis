heap 256
stack 200
entry start

; moves between double (d0 - d15) and word (r0 - r63) registers, and the
; arithmetic (sign preserving) shifts. the expected value is in each comment.
; the program ends with a deliberate fault so the register dump shows them.

start:
	; --- dwloaddr, dwloadrd, dwloaddrr, dwloadrrd ---
	dwloadlld 0x01234567, 0x89ABCDEF, d0
	dwloaddr d0, r0				; r0 = 89ABCDEF, the low word
	dwloadrd r0, d1				; d1 = 00000000 89ABCDEF, zero extended
	dwloaddrr d0, r1, r2			; r1 = 01234567, r2 = 89ABCDEF
	dwloadrrd r2, r1, d2			; d2 = 89ABCDEF 01234567
	dwloaddrr d0, r3, r3			; same register twice: low word wins,
						; r3 = 89ABCDEF

	; --- sign extend a word with dwloadrd and a shift pair ---
	loadlr 0x80000001, r4
	dwloadrd r4, d10			; d10 = 00000000 80000001
	dwlshiftdld d10, 0, 32, d10		; d10 = 80000001 00000000
	dwarshiftdld d10, 0, 32, d10		; d10 = FFFFFFFF 80000001

	; --- arshift: the sign bit is shifted in ---
	loadlr 0x80000000, r5
	loadlr 4, r6
	arshiftrrr r5, r6, r7			; r7  = F8000000
	arshiftlrr 0x7FFFFFF0, r6, r8		; r8  = 07FFFFFF, positive: zeros
	arshiftllr 0xFFFFFFFF, 0, r9		; r9  = FFFFFFFF, a count of 0
	arshiftllr 0x80000000, 31, r11		; r11 = FFFFFFFF
	arshiftllr 0x80000000, 36, r12		; r12 = F8000000, count is masked
	arshifthhr w0, w1, r13			; r13 = FFF00000
	arshiftllh 0x80000000, 1, out0		; out0 = C0000000
	arshifthhh w0, w1, out1			; out1 = FFF00000
	loadhr out0, r14
	loadhr out1, r15

	; --- dwarshift ---
	dwloadlld 0x80000000, 0, d3		; the most negative 64-bit value
	dwloadlld 0, 4, d4
	dwarshiftddd d3, d4, d5			; d5 = F8000000 00000000
	dwarshiftdld d3, 0, 63, d6		; d6 = FFFFFFFF FFFFFFFF
	dwarshiftldd 0x7FFFFFFF, 0xFFFFFFFF, d4, d7	; d7 = 07FFFFFF FFFFFFFF
	dwarshiftlld 0xFFFFFFFF, 0xFFFFFFF0, 0, 68, d8	; d8 = FFFFFFFF FFFFFFFF
	dwarshiftdld d3, 0, 0, d9		; d9 = 80000000 00000000

	loadlh 0, 100000			; fault on purpose to dump state

.data
w0:	.word 0xF0000000
w1:	.word 8
out0:	.word 0
out1:	.word 0
