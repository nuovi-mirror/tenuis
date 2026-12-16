f_vmspawn:			; bool vmspawn (word sp, word pc)
				; only r0-r4 are touched, as compiled code keeps
				; its variables in r5 and up across a call
	popr r4			; return address; r0 is left free because
				; spawn reports failure in it
	popr r1			; not needed; argument count known
	popr r2			; word sp, the new thread's stack pointer
	popr r3			; word pc, the new thread's entry point
	loadlr 0, r0		; spawn only writes r0 on failure, so clear it
	spawnrr r2, r3
	fjmpzrl r0, vmspawn_ok	; r0 is still zero, so the thread started
	pushl 0			; boolean false
	pushl 1			; 1 return argument
	jmpr r4			; return
vmspawn_ok:
	pushl 1			; boolean true
	pushl 1			; 1 return argument
	jmpr r4			; return
