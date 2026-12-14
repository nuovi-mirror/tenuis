				; a small demo program loader, reading
				; a standard tenuis program from stdin
				; and executing it
heap 8192
stack 800
entry start

start:
				; 1. read the 64 byte header, 
				; then code + data, one byte at a time
	loadlr filebuf, r10
	mullrr 4, r10, r10	; byte address of the buffer
	loadlr 0, r11		; bytes read so far
	loadlr 0, r25		; 0: reading header, 1: reading guest
	loadlr 64, r12		; bytes wanted: just the header at first
read:
	fjmperrl r11, r12, done
	addrrr r10, r11, r0
	loadlr 1, r1
	intl 4
	fjmperll r1, 1, got
				; interrupt 4 swallows a 0x04 byte and 
				; reports nothing read: put it back
	loadlr 4, r5
	bloadrfhir r5, r0
got:
	incr r11
	jmpl read
done:
	fjmperll r25, 1, load

				; 2. header is in: check the size, then 
				; read the rest
	loadhr hdr_code, r20
	loadhr hdr_data, r21
	addrrr r20, r21, r22	; guest words
	loadlr enter, r13	; window size
	loadlr 32, r14
	subrrr r13, r14, r23	; room for code + data
	ucmprrr r22, r23, r24
	jmpgrl r24, toobig
				; 3. read code + data straight into 
				; guest memory
	loadlr guestmem, r10
	mullrr 4, r10, r10
	loadlr 0, r11
	mullrr 4, r22, r12
	loadlr 1, r25		; header is done
	jmpl read

toobig:
	loadlr bigmsg, r0
	mullrr 4, r0, r0
	loadlr 16, r1
	intl 5
	halt

load:
enter:
				; 4. protect the loader; everything from 
				; "enter" up to guestmem is staff only
	loadlr enter, r1
	loadlr kdata, r2
	subrrr r2, r1, r2
	loadlr 13, r3		; R X S
	memmodrrr r1, r2, r3
	loadlr kdata, r1
	loadlr guestmem, r2
	subrrr r2, r1, r2
	loadlr 11, r3		; R W S
	memmodrrr r1, r2, r3

				; 5. map virtual 0 onto guestmem, then set 
				; the guest's permissions there
	loadlr 0, r0
	loadlr guestmem, r1
	loadrr r13, r2
	memmaprrr r0, r1, r2
	loadlr 3, r3		; whole window: R W
	memmodrrr r0, r2, r3
	loadlr 5, r3		; code only: R X
	memmodrrr r0, r20, r3
	loadhr hdr_entry, r4
	loadrr r23, r63		; guest stack, inside the window
	dropr r4


.data
kdata:
bigmsg:		.word 1735746931; 'guest too large'
		.word 1948284015
		.word 1864395873
		.word 1919378698
filebuf:	.word x4 0
hdr_code:	.word 0		; header word 4
hdr_data:	.word 0		; header word 5
hdr_entry:	.word 0		; header word 6
		.word x9 0	; rest of the 16 word header
guestmem:	.word x4096 0	; guest memory
