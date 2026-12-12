heap 16384
entry start

; clone of examples/c/monitor.c but in asm so 1000x better
; r8=10 r14=0 r10=number r11=pending r20=replay byte ptr (0=stdin)
; r22=call stack ptr (word addr 1536..)  r23=record byte ptr  r24=recording flag
; heap layout (words): 1024..1151 cells (v/g), 1536..2047 call stack, 3000 input scratch byte,
;   2048..  typed-line buffer (byte address 8192), 4096..6143 function bodies (N at byte address 16384 + N*128). Word 12000 is where the VM's
;   inputb padding write lands (4 * scratch byte address), so keep it unused.
; standards for fault handlers are followed

start:				; program entry point
idt_init:			; set up the idt table
	loadlh fault_byzero, idt_div
	loadlh fault_byzero, idt_mod
	loadlr idt, r62		; the fault pointer

				; make the IDT staff and read only
	loadlr idt, r0		; idt base
	loadlr 7, r1		; size
	loadlr 9, r3		; read-only, staff
	memmodrrr r0, r1, r2	; set the permissions

	dropl entry		; enter user mode
entry:				; normal entry point
	loadlr 8192, r27	; typed-line buffer start (byte address)
	loadlr 10, r8
	loadlr 0, r14
	loadlr 0, r10
	loadlr 0, r11
	loadlr 0, r20
	loadlr 1536, r22
	loadlr 0, r24

next:
	loadlr 0, r6
	fjmpzrl r20, readline
	bloadfhirr r20, r6	; replaying a line or a function body
	incr r20
	jmpl got_char

readline:			; collect a line of input
	printh prompt
	loadlr 8192, r25
rl_char:
	loadlr 12000, r0	; byte address of scratch word 3000
	loadlr 1, r1
	intl 4			; read one byte (echoed)
	loadlr 0, r6
	bloadfhirr r0, r6
	fjmperll r6, 10, rl_done
	fjmperll r6, 13, rl_done
	fjmperll r6, 127, rl_bs
	fjmperll r6, 8, rl_bs
	bloadrfhir r6, r25
	incr r25
	jmpl rl_char
rl_bs:				; backspace handling
	fjmperrl r25, r27, rl_char
	decr r25
	printh erase
	jmpl rl_char
rl_done:			; Enter handling
	loadlr 0, r6
	bloadrfhir r6, r25
	loadrfhir r20, r22	; save r20 (0 = terminal) on the call stack
	incr r22
	loadlr 8192, r20
	jmpl next

got_char:
	fjmpzrl r24, normal
	fjmperll r6, 59, endrec	; ';' ends a definition
	fjmperll r6, 0, recnl	; end of a typed line while recording
	bloadrfhir r6, r23	; record the char
	incr r23
	jmpl next
recnl:
	loadlr 32, r6
	bloadrfhir r6, r23	; line break becomes a space in the body
	incr r23
	jmpl ret
endrec:
	loadlr 0, r6
	bloadrfhir r6, r23	; NUL terminator
	loadlr 0, r24
	jmpl next

normal:
	addlrr 4294967248, r6, r7
	cmprrr r14, r7, r9
	jmpgrl r9, nondigit	; negative (signed compare) -> not a digit
	cmprrr r8, r7, r9
	jmpgrl r9, digit	; 10 > r7 -> digit
nondigit:
	fjmpzrl r11, dispatch
	pushr r10
	loadlr 0, r10
	loadlr 0, r11

dispatch:
	fjmperll r6, 43, add		; +
	fjmperll r6, 45, sub		; -
	fjmperll r6, 42, mul		; *
	fjmperll r6, 47, div		; /
	fjmperll r6, 37, mod		; %
	fjmperll r6, 112, print		; p
	fjmperll r6, 99, dup		; c
	fjmperll r6, 115, swap		; s
	fjmperll r6, 100, drop		; d
	fjmperll r6, 62, gt		; >
	fjmperll r6, 61, eq		; =
	fjmperll r6, 58, define		; :
	fjmperll r6, 106, call		; j
	fjmperll r6, 122, callz		; z
	fjmperll r6, 118, setv		; v
	fjmperll r6, 103, getv		; g
	fjmperll r6, 119, poke		; w
	fjmperll r6, 114, peek		; r
	fjmperll r6, 108, vgoto		; l
	fjmperll r6, 35, ppc		; #
	fjmperll r6, 0, ret		; NUL
	fjmperll r6, 113, quit		; q
	jmpl next

digit:
	mullrr 10, r10, r10
	addrrr r10, r7, r10
	loadlr 1, r11
	jmpl next

add:
	popr r2
	popr r3
	addrrr r3, r2, r3
	pushr r3
	jmpl next
sub:
	popr r2
	popr r3
	subrrr r3, r2, r3
	pushr r3
	jmpl next
mul:
	popr r2
	popr r3
	mulrrr r3, r2, r3
	pushr r3
	jmpl next
div:
	popr r2
	popr r3
	divrrr r3, r2, r3
	pushr r3
	jmpl next
mod:
	popr r2
	popr r3
	modrrr r3, r2, r3
	pushr r3
	jmpl next
dup:
	popr r2
	pushr r2
	pushr r2
	jmpl next
swap:
	popr r2
	popr r3
	pushr r2
	pushr r3
	jmpl next
drop:
	popr r2
	jmpl next
ppc:
	loadpcr r2
	pushr r2
	jmpl next
gt:
	popr r2
	popr r3
	cmprrr r3, r2, r4
	jmpgrl r4, push0
	pushl 1
	jmpl next
eq:
	popr r2
	popr r3
	cmprrr r3, r2, r4
	jmperl r4, push0
	pushl 1
	jmpl next
push0:
	pushl 0
	jmpl next

setv:				; addr value v -> cell[addr] = value
	popr r2
	popr r3
	addlrr 1024, r3, r3
	jmpl wr
getv:				; addr g -> push cell[addr]
	popr r3
	addlrr 1024, r3, r3
	jmpl rd
poke:				; data addr w -> VM word [addr] = data
	popr r3
	popr r2
wr:
	loadrfhir r2, r3
	jmpl next
peek:				; addr r -> push VM word [addr]
	popr r3
rd:
	loadfhirr r3, r2
	pushr r2
	jmpl next

define:				; N :  -> start recording into function N
	popr r2
	mullrr 128, r2, r23
	addlrr 16384, r23, r23
	loadlr 1, r24
	jmpl next
vgoto:
	popr r2
	jmpr r2
	jmpl next		; just incase we somehow end up back here
callz:				; func cond z -> call func if cond == 0
	popr r4
	popr r2
	fjmpnerll r4, 0, next
	jmpl docall
call:				; N j
	popr r2
docall:
	loadrfhir r20, r22	; save return pointer on the call stack
	incr r22
	mullrr 128, r2, r20
	addlrr 16384, r20, r20
	jmpl next
ret:
	decr r22
	loadfhirr r22, r20
	jmpl next

print:
	loadlh 0, nbuf
	loadlh 0, nbuf1
	popr r0
	loadlr nbuf, r1
	loadlr 4, r2
	intl 2
	loadrr r0, r1
	loadlr nbuf, r0
	intl 0
	printh nl
	jmpl next
quit:
	halt

byzero_modcheck:
	fjmpnerll r54, 3, quit
	jmpl fault_byzero_return

				; IDT / fault table
fault_byzero:			; divide or modulo by zero
	popr r54
	popr r55
	fjmpnerll r54, 2, byzero_modcheck
fault_byzero_return:
	printl "Divi"
	printl "de o"
	printl "r mo"
	printl "dulo"
	printl " By "
	printl "Zero"
	printl "; pu"
	printl "shin"
	printl "g ze"
	printl "ro\n\0"
	loadlr 0, r3		; div and mod uses r3, so we skip the
				; faulting instruction and swap out
				; it's register, causing it to push 0
	addlrr 4, r55, r55	; divrrr/modrrr is 4 words; skip the opcode
	pushr r55		; the return address
	iret			; return from fault

.data
prompt: 	.word "> \0\0"
nl:		.word "\n\0\0\0"
erase:		.word 136316928	; backspace, space, backspace
nbuf:		.word 0
nbuf1:		.word x3 0

idt:		.word x2 0	; 0-1 : unused here
idt_div:	.word 0		; 2   : divive by zero
idt_mod:	.word 0		; 3   : modulo by zero
idt_spare:	.word x4 0	; 4-7 : unused here
