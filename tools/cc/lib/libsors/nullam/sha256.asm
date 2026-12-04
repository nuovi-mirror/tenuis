f_sha256:		; word sha256 (byte *word, const byte *in, word words);
	popr r3		; return address
	popr r0		; not needed; count known
	popr r0		; word *out
	popr r1		; const byte *in
	popr r2		; word words
	intl 6		; generate the hash
	pushl r0	; the hash
	pushl 1		; 1 return
	jmpr r3		; return from routine
