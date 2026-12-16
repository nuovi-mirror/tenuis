				; bool thread_exit (void)
				; Not called; thread_spawn builds a thread's stack
				; so that when its function returns, it returns
				; here, with the stack looking like
				;
				;	return count    <- top
				;	return values
				;	word *set
				;	word value
				;
				; Drop whatever the function returned, atomically
				; store value to *set, and stop the thread.
f_thread_exit:
	popr r0			; the function's return count
	subrrr r63, r0, r63	; drop its return values, if it had any
	popr r3			; word *set
	popr r2			; word value
	astorerr r2, r3		; *set = value
	stop			; the stack is not touched again, so a thread
				; that sees *set change may free it
