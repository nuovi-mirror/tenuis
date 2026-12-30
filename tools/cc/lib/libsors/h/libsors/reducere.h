#ifndef __libsors_reducere_h_
#define __libsors_reducere_h_

#include <libsors/summa.h>

typedef struct {
	const byte *in;
	word len, pos;
	word bitbuf, bitcnt;
	bool error;		/* sticky: set once input runs out */
} bitreader;

typedef struct {
	word count[16];		/* number of codes of each length */
	word symbol[288];	/* symbols in canonical code order */
} huffman;

void bitinit (bitreader *b, const byte *in, word len);
word getbits (bitreader *b, word n);			/* n <= 16 */

/* 0: complete, >0: incomplete, <0: oversubscribed */
word huffbuild (huffman *h, const byte *lengths, word n);
word huffdecode (bitreader *b, const huffman *h);	/* -1 on error */

void hufffixed (huffman *lit, huffman *dist);
bool huffdynamic (bitreader *b, huffman *lit, huffman *dist);

#define REDUCERE_OK		0
#define REDUCERE_TRUNCATED	(-1)	/* input ended early */
#define REDUCERE_BADDATA	(-2)	/* invalid deflate stream */
#define REDUCERE_NOSPACE	(-3)	/* output buffer too small */
#define REDUCERE_BADHEADER	(-4)	/* invalid gzip header */
#define REDUCERE_BADCHECK	(-5)	/* CRC or length mismatch */

/* deflate stuff */
word inflate (byte *out, word outsize, const byte *in, word inlen, word *outlen, word *used);

/* length of the gzip header at in, or a negative error */
word gzipheader (const byte *in, word len);

/* decompress a whole gzip file, including concatenated members */
word gunzip (byte *out, word outsize, const byte *in, word inlen, word *outlen);

/* push-style gzip decompression */
#define REDUCERE_END		1	/* a member finished and verified */

typedef struct {
	/* set by the caller, advanced by gzpush */
	const byte *nextin;
	word availin;
	byte *nextout;
	word availout;

	/* private */
	bool raw;
	word state, error;
	word bitbuf, bitcnt;
	word code, first, index, codelen;	/* partial huffman symbol */
	word flags, count, hcrc, value;
	word final, len, back, sym;
	word nlit, ndist, ncode;
	word crc, total, wpos, have;
	huffman lit;
	huffman dist;
	byte lengths[320];
	byte window[32768];
} gzstream;

/* start a new member; leaves the four caller fields alone */
void gzinit (gzstream *s);

word gzpush (gzstream *s);

#define INFLATE_RAW		0
#define INFLATE_ZLIB		1
#define INFLATE_GZIP		2
#define REDUCERE_BADHANDLE	(-6)
#define REDUCERE_NOMEM		(-7)

typedef struct {
	/* set by the caller, advanced by inflatepush */
	const byte *nextin;
	word availin;
	byte *nextout;
	word availout;
} inflatestream;

word inflateopen (word format);			/* a handle, or a negative error */
word inflatepush (word handle, inflatestream *s);	/* as gzpush */
word inflateclose (word handle);

#include <reducere/huffman.c>
#include <reducere/inflate.c>
#include <reducere/gzip.c>
#include <reducere/stream.c>

#endif
