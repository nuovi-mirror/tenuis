f_fgoto:			; bool fgoto (word addr)
	popr r0			; return address
	popr r1			; not needed; argument count known
	popr r1			; address to jump to
	pushr r1		; save the return address for later
	jmpr r1			; jump
				; we dont need to do this since 
				; we are not at this address anymore
				; but still just in case we somehow
				; make it back here
	popr r1			; grab the return address back
	pushl 1			; boolean true
	pushl 1			; 1 return argument
	jmpr r1			; return
