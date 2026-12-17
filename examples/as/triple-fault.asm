heap 4096
stack 128
entry start

start:
	loadlr 100, r0
	loadlr 10, r1
	loadlr 0, r2
	memmodrrr r0, r1, r2
	loadlr 103, r63
	pushl 0
