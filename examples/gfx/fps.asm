f_fps_start:			; void fps_start (void)
	popr r4			; return address
	popr r0			; argument count
	pushl fps_tick		; handler
	pushl 1			; timer id
	pushl 1000		; milliseconds
	intl 11
	popr r0			; status
	pushl 0			; no return values
	jmpr r4

fps_tick:			; runs once a second, uses no registers
	poph fps_junk		; id
	poph fps_junk		; elapsed
	loadhh g_frames, g_fps
	loadlh 0, g_frames
	pushl fps_tick		; restart the one-shot timer
	pushl 1
	pushl 1000
	intl 11
	poph fps_junk		; status
	jmps
.data
fps_junk: .word 0
