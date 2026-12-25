#include <libsors/reducere.h>

const word __lenbase[29] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23,
	27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
const word __lenextra[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2,
	2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
const word __distbase[30] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97,
	129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145,
	8193, 12289, 16385, 24577};
const word __distextra[30] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5,
	6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};

word __stored (bitreader *b, byte *out, word outsize, word *n) {
	/* getbits never holds a whole spare byte, so dropping bits aligns */
	b->bitbuf = 0;
	b->bitcnt = 0;

	word len = getbits(b, 16);
	word nlen = getbits(b, 16);
	if (b->error) return REDUCERE_TRUNCATED;
	if ((len ^ 0xffff) != nlen) return REDUCERE_BADDATA;
	if (len > b->len - b->pos) return REDUCERE_TRUNCATED;
	if (len > outsize - *n) return REDUCERE_NOSPACE;

	for (word i = 0; i < len; i++) out[(*n)++] = b->in[b->pos++];

	return REDUCERE_OK;
}

word __codes (bitreader *b, const huffman *lit, const huffman *dist,
		byte *out, word outsize, word *n) {
	while (true) {
		word s = huffdecode(b, lit);
		if (s < 0) break;
		if (s == 256) return REDUCERE_OK;

		if (s < 256) {
			if (*n >= outsize) return REDUCERE_NOSPACE;
			out[(*n)++] = s;
			continue;
		}

		s -= 257;
		if (s >= 29) return REDUCERE_BADDATA;
		word len = __lenbase[s] + getbits(b, __lenextra[s]);

		word d = huffdecode(b, dist);
		if (d < 0) break;
		word back = __distbase[d] + getbits(b, __distextra[d]);

		if (b->error) return REDUCERE_TRUNCATED;
		if (back > *n) return REDUCERE_BADDATA;
		if (len > outsize - *n) return REDUCERE_NOSPACE;

		/* byte by byte: source and destination may overlap */
		while (len-- > 0) {
			out[*n] = out[*n - back];
			(*n)++;
		}
	}

	if (b->error) return REDUCERE_TRUNCATED;
	return REDUCERE_BADDATA;
}

word inflate (byte *out, word outsize, const byte *in, word inlen,
		word *outlen, word *used) {
	bitreader b;
	huffman lit;
	huffman dist;
	word final = 0;

	bitinit(&b, in, inlen);
	*outlen = 0;

	while (!final) {
		final = getbits(&b, 1);
		word type = getbits(&b, 2);
		if (b.error) return REDUCERE_TRUNCATED;

		word r;
		if (type == 0)
			r = __stored(&b, out, outsize, outlen);
		else if (type == 3)
			return REDUCERE_BADDATA;
		else {
			if (type == 1)
				hufffixed(&lit, &dist);
			else if (!huffdynamic(&b, &lit, &dist)) {
				if (b.error) return REDUCERE_TRUNCATED;
				return REDUCERE_BADDATA;
			}
			r = __codes(&b, &lit, &dist, out, outsize, outlen);
		}

		if (r != REDUCERE_OK) return r;
	}

	*used = b.pos;
	return REDUCERE_OK;
}
