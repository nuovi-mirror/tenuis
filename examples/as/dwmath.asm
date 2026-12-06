heap 128
stack 100
entry start

; 20! with 64-bit registers: a loop using dwmulddd, dwsubdld (register minus
; literal), and dwcmpdlr whose packed result drives the ordinary jmpnerl.
; 20! = 2432902008176640000 = 0x21C3677C82B40000 and fits in 64 bits, but
; not in 32. the program ends with a deliberate fault so vmdump prints d1.

start:
	dwloadlld 0, 20, d0		; n = 20
	dwloadlld 0, 1, d1		; acc = 1

loop:
	dwmulddd d1, d0, d1		; acc = acc * n
	dwsubdld d0, 0, 1, d0		; n = n - 1
	dwcmpdlr d0, 0, 0, r0		; compare n with 0 -> packed bitmap in r0
	jmpnerl r0, loop		; again while n != 0

	loadlh 0, 100000		; fault on purpose to dump state
