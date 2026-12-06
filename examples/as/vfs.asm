; create file /tmp/vfsdemo.txt before running this

heap 512
entry start

start:
	loadlr 0, r7			; r7 stays zero, for checking statuses

	; open for writing (flags: 1 = read, 2 = write)
	mulllr path, 4, r0		; byte address of the path
	loadlr 17, r1			; path length in bytes
	loadlr 2, r2
	intl 7
	cmprrr r0, r7, r6
	jmpnerl r6, fail
	loadrr r1, r8			; r8 = file descriptor

	; write 20 bytes at offset 0
	loadrr r8, r0			; descriptor
	mulllr msg, 4, r1		; byte address of the data
	loadlr 0, r2			; size, high word
	loadlr 20, r3			; size, low word
	loadlr 0, r4			; offset, high word
	loadlr 0, r5			; offset, low word
	intl 9
	cmprrr r0, r7, r6
	jmpnerl r6, fail

	; close it
	loadrr r8, r0
	intl 10
	cmprrr r0, r7, r6
	jmpnerl r6, fail

	; re-open for reading
	mulllr path, 4, r0
	loadlr 17, r1
	loadlr 1, r2
	intl 7
	cmprrr r0, r7, r6
	jmpnerl r6, fail
	loadrr r1, r8

	; read 20 bytes back from offset 0
	loadrr r8, r0
	mulllr buf, 4, r1		; where to put the data
	loadlr 0, r2
	loadlr 20, r3
	loadlr 0, r4
	loadlr 0, r5
	intl 8
	cmprrr r0, r7, r6
	jmpnerl r6, fail

	; close it again
	loadrr r8, r0
	intl 10

	; print what was read back
	mulllr buf, 4, r0
	loadlr 20, r1
	intl 5
	halt

fail:
	mulllr errmsg, 4, r0
	loadlr 10, r1
	intl 5
	halt

.data
path:	.word "%tem"			; "%temp/vfsdemo.txt", 17 bytes
	.word "p/vf"
	.word "sdem"
	.word "o.tx"
	.word "t\0\0\0"
msg:	.word "Hell"			; "Hello from the VFS!\n", 20 bytes
	.word "o fr"
	.word "om t"
	.word "he V"
	.word "FS!\n"
errmsg:	.word "VFS "			; "VFS error\n", 10 bytes
	.word "erro"
	.word "r\n\0\0"
buf:	.word 0
	.word 0
	.word 0
	.word 0
	.word 0
