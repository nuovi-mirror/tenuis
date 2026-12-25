#ifndef __libsors_reducere_h_
#define __libsors_reducere_h_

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

#include <reducere/huffman.c>

#endif
