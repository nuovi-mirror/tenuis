f_atomic_add:			; word atomic_add (word *p, word by)
	popr r0			; return address
	popr r1			; not needed
	popr r1			; word *p
	popr r2			; word by
	faddrrr r1, r2, r3
	pushr r3		; the old value
	pushl 1			; 1 return
	jmpr r0			; return
