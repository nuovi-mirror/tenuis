#ifndef __libsonus_conv_h_
#define __libsonus_conv_h_

/* all stereo, interleaved left then right */
#define AFMT_CD 1		/* 44100 Hz, 16 bit little endian */
#define AFMT_S24LE_96K 2	/* 96000 Hz, packed 24 bit little endian */
#define AFMT_SONUS 3		/* 48000 Hz, 32 bit big endian: sonus() */
#define AFMT_S32LE_48K 4	/* 48000 Hz, 32 bit little endian */
#define AFMT_S24LE_48K 5	/* 48000 Hz, packed 24 bit little endian */

struct aconv {
	word fmt;
	word fmtto;
	word frac;		/* CD position, in 160ths of a frame */
	word fill;		/* bytes in hold */
	byte hold[12];		/* input not yet used up */
};

void aconv_init (struct aconv *s, word fmt, word fmtto);
bool, word, word aconv_push (struct aconv *s, byte *src, word srcsize, byte *dst, word dstsize);
bool, word aconv_flush (struct aconv *s, byte *dst, word dstsize);
bool, word aconv (word fmt, word fmtto, byte *src, word srcsize, byte *dst, word dstsize);

#include <conv/conv.c>

#endif
