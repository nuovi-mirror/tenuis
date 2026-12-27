#include <libsors/reducere.h>

void bitinit (bitreader *b, const byte *in, word len) {
	b->in = in;
	b->len = len;
	b->pos = 0;
	b->bitbuf = 0;
	b->bitcnt = 0;
	b->error = false;
}

word getbits (bitreader *b, word n) {
	while (b->bitcnt < n) {
		if (b->pos >= b->len) {
			b->error = true;
			return 0;
		}

		b->bitbuf |= (b->in[b->pos++] & 255) << b->bitcnt;
		b->bitcnt += 8;
	}

	word v = b->bitbuf & ((1 << n) - 1);
	b->bitbuf = (unsigned word)b->bitbuf >> n;
	b->bitcnt -= n;

	return v;
}

word huffbuild (huffman *h, const byte *lengths, word n) {
	word offset[16];

	for (word i = 0; i < 16; i++) h->count[i] = 0;
	for (word i = 0; i < n; i++) h->count[lengths[i]]++;

	/* unused code space, doubling with each extra bit */
	word left = 1;
	for (word len = 1; len < 16; len++) {
		left = (left << 1) - h->count[len];
		if (left < 0) return left;
	}

	offset[1] = 0;
	for (word len = 1; len < 15; len++)
		offset[len + 1] = offset[len] + h->count[len];

	for (word i = 0; i < n; i++)
		if (lengths[i] != 0) h->symbol[offset[lengths[i]]++] = i;

	return left;
}

word huffdecode (bitreader *b, const huffman *h) {
	word code = 0, first = 0, index = 0;

	for (word len = 1; len < 16; len++) {
		code |= getbits(b, 1);
		if (b->error) return -1;

		word count = h->count[len];
		if (code - first < count) return h->symbol[index + code - first];

		index += count;
		first = (first + count) << 1;
		code <<= 1;
	}

	return -1;
}

void hufffixed (huffman *lit, huffman *dist) {
	byte lengths[288];
	word i = 0;

	while (i < 144) lengths[i++] = 8;
	while (i < 256) lengths[i++] = 9;
	while (i < 280) lengths[i++] = 7;
	while (i < 288) lengths[i++] = 8;
	huffbuild(lit, lengths, 288);

	for (i = 0; i < 30; i++) lengths[i] = 5;
	huffbuild(dist, lengths, 30);
}

/* incomplete codes are only legal when there is at most one 1-bit code */
bool __huffok (const huffman *h, word left, word n) {
	if (left == 0) return true;
	return left > 0 && h->count[0] + h->count[1] == n;
}

/* read the tables that follow the header of a dynamic block */
bool huffdynamic (bitreader *b, huffman *lit, huffman *dist) {
	const byte order[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5,
		11, 4, 12, 3, 13, 2, 14, 1, 15};
	byte lengths[320];

	word nlit = getbits(b, 5) + 257;
	word ndist = getbits(b, 5) + 1;
	word ncode = getbits(b, 4) + 4;
	if (nlit > 286 || ndist > 30) return false;

	for (word i = 0; i < 19; i++) lengths[i] = 0;
	for (word i = 0; i < ncode; i++) lengths[order[i]] = getbits(b, 3);

	/* lit is borrowed to hold the code length code */
	if (b->error || huffbuild(lit, lengths, 19) != 0) return false;

	word i = 0;
	while (i < nlit + ndist) {
		word sym = huffdecode(b, lit);
		if (sym < 0) return false;

		if (sym < 16) {
			lengths[i++] = sym;
			continue;
		}

		word value = 0, repeat;
		if (sym == 16) {
			if (i == 0) return false;
			value = lengths[i - 1];
			repeat = 3 + getbits(b, 2);
		}
		else if (sym == 17) repeat = 3 + getbits(b, 3);
		else repeat = 11 + getbits(b, 7);

		if (b->error || i + repeat > nlit + ndist) return false;
		while (repeat-- > 0) lengths[i++] = value;
	}

	if (lengths[256] == 0) return false;	/* no end of block code */

	word left = huffbuild(lit, lengths, nlit);
	if (!__huffok(lit, left, nlit)) return false;

	left = huffbuild(dist, lengths + nlit, ndist);
	return __huffok(dist, left, ndist);
}
