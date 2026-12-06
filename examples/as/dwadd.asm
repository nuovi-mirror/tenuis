heap 256
stack 200
entry start

start:
	dwloadlld 0x00000000, 0xFFFFFFFF, d0	; d0 = 0x00000000FFFFFFFF
	dwloadlld 0x00000000, 0x00000001, d1	; d1 = 1
	dwloadlld 0xFFFFFFFF, 0xFFFFFFFF, d3	; d3 = all ones (-1)

	dwaddddd d0, d1, d2			; d2 = 0x0000000100000000 (carry into high word)
	dwaddddd d3, d1, d4			; d4 = 0 (wraps)
	dwaddddd d0, d0, d5			; d5 = 0x00000001FFFFFFFE

	dwloadlld 0, 5, d6			; d6 = 5
	dwaddddd d6, d6, d6			; d6 = 10 (destination is both sources)

	dwaddldd 1, 0, d0, d7			; d7 = 0x00000001FFFFFFFF
	dwaddldd 0, 1, d3, d8			; d8 = 0 (-1 + 1 wraps)
	dwaddldd 0, 3, d6, d6			; d6 = 13 (destination is a source)

	dwaddlld 0, 0xFFFFFFFF, 0, 1, d9	; d9 = 0x0000000100000000
	dwaddlld 0x7FFFFFFF, 0xFFFFFFFF, 0, 1, d10 ; d10 = 0x8000000000000000 (wraps, no fault)
	dwaddlld 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, d15 ; d15 = -2

	loadlr 7, r0				; r0 survives: the 6-word dwaddlld above
	loadlh 0, 100000			; fault on purpose to dump state
