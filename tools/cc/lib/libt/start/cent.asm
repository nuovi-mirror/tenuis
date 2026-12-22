					; defines main stuff

.data
__libt_temp:		.word 0		; a spot for temp data
__libt_garbage:		.word 0 	; a spot to place garbage into
__libt_zero:		.word x8 0	; constant zero data
__libt_zero_size:	.word 8	
__libt_argv:		.word x65 0	; 64 arguments and a null
__libt_argbuf:		.word x1024 0	; their strings
__libt_args_err:	.word x8 "libt: arguments too large\n"
