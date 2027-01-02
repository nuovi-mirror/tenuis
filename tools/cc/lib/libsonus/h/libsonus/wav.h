#ifndef __libsonus_wav_h_
#define __libsonus_wav_h_

#include <libsonus/conv.h>

struct wavtoraw {
	word state;
	word fmt;		/* AFMT_ once known, else 0 */
	word left;		/* bytes left in this part; -1 unbounded */
	word skip;		/* to skip after the fmt chunk */
	word fill;		/* bytes in hold */
	word total;		/* samples written, in bytes */
	byte hold[40];
};

struct rawtowav {
	word fmt;		/* 0 if the stream failed */
	word datasize;		/* as given to init */
	word total;		/* bytes of samples taken */
	word sent;		/* bytes of header written */
	byte header[44];
};

bool, word wavfmt (byte *src, word srcsize);
bool, word wavtoraw (byte *src, word srcsize, byte *dst, word dstsize);
bool, word rawtowav (word fmt, byte *src, word srcsize, byte *dst, word dstsize);

void wavtoraw_init (struct wavtoraw *s);
bool, word, word wavtoraw_push (struct wavtoraw *s, byte *src, word srcsize, byte *dst, word dstsize);
bool, word wavtoraw_flush (struct wavtoraw *s, byte *dst, word dstsize);

void rawtowav_init (struct rawtowav *s, word fmt, word datasize);
bool, word, word rawtowav_push (struct rawtowav *s, byte *src, word srcsize, byte *dst, word dstsize);
bool, word rawtowav_flush (struct rawtowav *s, byte *dst, word dstsize);
bool, word rawtowav_header (struct rawtowav *s, byte *dst, word dstsize);

#include <wav/wav.c>

#endif
