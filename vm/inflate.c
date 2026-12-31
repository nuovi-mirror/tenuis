#include <stdlib.h>
#include <string.h>
#include "vm.h"
#include "inflate.h"

/* deflate, zlib and gzip decoder, based on the old libsors reducere
 * one (which was since moved to an interrupt, which was then moved here) */

enum {
	S_MAGIC, S_SKIP, S_FLAGS, S_FIXED, S_XLEN, S_EXTRA, S_NAME, S_COMMENT,
	S_HCRC, S_ZHEAD, S_BLOCK, S_SLEN, S_SNLEN, S_STORED, S_COUNTS, S_CLENS,
	S_SYMS, S_REPEAT, S_PUT, S_LIT, S_LENEXTRA, S_DIST, S_DISTEXTRA, S_MATCH,
	S_TRAILER, S_CRC, S_ISIZE, S_ADLER, S_DONE, S_ERROR
};

typedef struct {
	hword count[16];
	hword symbol[288];
} huff;

struct zstream {
	int format, state, error;
	word bitbuf, bitcnt;
	word code, first, index, codelen;	/* partial huffman symbol */
	word flags, count, hcrc, value;
	word final, len, back, sym;
	word nlit, ndist, ncode;
	word crc, adler_a, adler_b, total, wpos, have;
	huff lit, dist;
	byte lengths[320];
	byte window[32768];
};

static word crc_byte (word crc, byte c) {
	crc ^= c;
	for (int k = 0; k < 8; k++)
		crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
	return crc;
}

static int need (struct zstream *s, struct zbuf *io, word n) {
	while (s->bitcnt < n) {
		if (io->inlen == 0) return 0;
		s->bitbuf |= (word)*io->in << s->bitcnt;
		io->in++;
		io->inlen--;
		s->bitcnt += 8;
	}
	return 1;
}

static word take (struct zstream *s, word n) {
	word v = s->bitbuf & ((1u << n) - 1u);

	s->bitbuf >>= n;
	s->bitcnt -= n;
	return v;
}

/* one gzip header byte, included in the header CRC; -1 if input ran out */
static int hbyte (struct zstream *s, struct zbuf *io) {
	if (!need(s, io, 8)) return -1;

	byte c = (byte)take(s, 8);
	s->hcrc = crc_byte(s->hcrc, c);
	return c;
}

/* 0: complete, >0: incomplete, <0: oversubscribed */
static int build (huff *h, const byte *lengths, unsigned n) {
	unsigned offset[16];

	memset(h->count, 0, sizeof h->count);
	for (unsigned i = 0; i < n; i++) h->count[lengths[i]]++;

	int left = 1;
	for (unsigned len = 1; len < 16; len++) {
		left = (left << 1) - h->count[len];
		if (left < 0) return left;
	}

	offset[1] = 0;
	for (unsigned len = 1; len < 15; len++) offset[len + 1] = offset[len] + h->count[len];
	for (unsigned i = 0; i < n; i++)
		if (lengths[i] != 0) h->symbol[offset[lengths[i]]++] = (hword)i;
	return left;
}

/* incomplete codes are only legal when there is at most one 1-bit code */
static int usable (const huff *h, int left, unsigned n) {
	if (left == 0) return 1;
	return left > 0 && (unsigned)h->count[0] + h->count[1] == n;
}

static void fixed (huff *lit, huff *dist) {
	byte lengths[288];
	unsigned i = 0;

	while (i < 144) lengths[i++] = 8;
	while (i < 256) lengths[i++] = 9;
	while (i < 280) lengths[i++] = 7;
	while (i < 288) lengths[i++] = 8;
	build(lit, lengths, 288);
	for (i = 0; i < 30; i++) lengths[i] = 5;
	build(dist, lengths, 30);
}

/* resumable: -1 bad code, -2 needs input */
static int decode (struct zstream *s, struct zbuf *io, const huff *h) {
	while (s->codelen < 16) {
		if (!need(s, io, 1)) return -2;
		s->code |= take(s, 1);

		word count = h->count[s->codelen];
		if (s->code - s->first < count) {
			int sym = h->symbol[s->index + s->code - s->first];
			s->code = s->first = s->index = 0;
			s->codelen = 1;
			return sym;
		}

		s->index += count;
		s->first = (s->first + count) << 1;
		s->code <<= 1;
		s->codelen++;
	}
	return -1;
}

static void emit (struct zstream *s, struct zbuf *io, byte c) {
	*io->out++ = c;
	io->outlen--;
	s->total++;
	s->window[s->wpos] = c;
	s->wpos = (s->wpos + 1) & 32767u;
	if (s->have < 32768) s->have++;

	if (s->format == F_GZIP) s->crc = crc_byte(s->crc, c);
	else if (s->format == F_ZLIB) {
		s->adler_a = (s->adler_a + c) % 65521u;
		s->adler_b = (s->adler_b + s->adler_a) % 65521u;
	}
}

static int run (struct zstream *s, struct zbuf *io) {
	static const hword lenbase[29] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17,
		19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
	static const byte lenextra[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2,
		2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
	static const hword distbase[30] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49,
		65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145,
		8193, 12289, 16385, 24577};
	static const byte distextra[30] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5,
		6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};
	static const byte order[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5,
		11, 4, 12, 3, 13, 2, 14, 1, 15};
	int c;

	for (;;) {
		switch (s->state) {
		case S_MAGIC:	/* 1f 8b 08 */
			if ((c = hbyte(s, io)) < 0) return Z_OK;
			if (c != (s->count == 0 ? 0x1f : s->count == 1 ? 0x8b : 8)) return Z_BADHEADER;
			if (++s->count == 3) s->state = S_FLAGS;
			break;
		case S_FLAGS:
			if ((c = hbyte(s, io)) < 0) return Z_OK;
			if (c & 0xe0) return Z_BADHEADER;
			s->flags = (word)c;
			s->count = 6;	/* mtime, xfl, os */
			s->state = S_SKIP;
			break;
		case S_SKIP:
		case S_EXTRA:
			while (s->count > 0) {
				if (hbyte(s, io) < 0) return Z_OK;
				s->count--;
			}
			s->state = s->state == S_SKIP ? S_FIXED : S_NAME;
			break;
		case S_FIXED:
			s->state = (s->flags & 4) ? S_XLEN : S_NAME;
			break;
		case S_XLEN:	/* count is 0 here, then 1 */
			if ((c = hbyte(s, io)) < 0) return Z_OK;
			if (s->count == 0) {
				s->value = (word)c;
				s->count = 1;
				break;
			}
			s->count = s->value | ((word)c << 8);
			s->state = S_EXTRA;
			break;
		case S_NAME:
		case S_COMMENT:
			if (s->flags & (s->state == S_NAME ? 8u : 16u)) {
				do {
					if ((c = hbyte(s, io)) < 0) return Z_OK;
				} while (c != 0);
			}
			s->state = s->state == S_NAME ? S_COMMENT : S_HCRC;
			break;
		case S_HCRC:
			if (s->flags & 2) {
				word want = ~s->hcrc & 0xffffu;
				if (!need(s, io, 16)) return Z_OK;
				if (take(s, 16) != want) return Z_BADCHECK;
			}
			s->state = S_BLOCK;
			break;
		case S_ZHEAD: {
			if (!need(s, io, 16)) return Z_OK;
			word cmf = take(s, 8), flg = take(s, 8);
			/* deflate, window up to 32K, no preset dictionary */
			if ((cmf & 15) != 8 || (cmf >> 4) > 7 || (cmf * 256 + flg) % 31 != 0 || (flg & 0x20))
				return Z_BADHEADER;
			s->state = S_BLOCK;
			break;
		}

		case S_BLOCK:
			if (!need(s, io, 3)) return Z_OK;
			s->final = take(s, 1);
			c = (int)take(s, 2);
			if (c == 3) return Z_BADDATA;
			if (c == 0) {
				take(s, s->bitcnt);	/* align */
				s->state = S_SLEN;
			} else if (c == 1) {
				fixed(&s->lit, &s->dist);
				s->state = S_LIT;
			} else s->state = S_COUNTS;
			break;
		case S_SLEN:
			if (!need(s, io, 16)) return Z_OK;
			s->len = take(s, 16);
			s->state = S_SNLEN;
			break;
		case S_SNLEN:
			if (!need(s, io, 16)) return Z_OK;
			if ((s->len ^ 0xffffu) != take(s, 16)) return Z_BADDATA;
			s->state = S_STORED;
			break;
		case S_STORED:
			while (s->len > 0) {
				if (io->outlen == 0 || !need(s, io, 8)) return Z_OK;
				emit(s, io, (byte)take(s, 8));
				s->len--;
			}
			s->state = s->final ? S_TRAILER : S_BLOCK;
			break;

		case S_COUNTS:
			if (!need(s, io, 14)) return Z_OK;
			s->nlit = take(s, 5) + 257;
			s->ndist = take(s, 5) + 1;
			s->ncode = take(s, 4) + 4;
			if (s->nlit > 286 || s->ndist > 30) return Z_BADDATA;
			memset(s->lengths, 0, 19);
			s->count = 0;
			s->state = S_CLENS;
			break;
		case S_CLENS:
			while (s->count < s->ncode) {
				if (!need(s, io, 3)) return Z_OK;
				s->lengths[order[s->count++]] = (byte)take(s, 3);
			}
			/* lit is borrowed to hold the code length code */
			if (build(&s->lit, s->lengths, 19) != 0) return Z_BADDATA;
			s->count = 0;
			s->state = S_SYMS;
			break;
		case S_SYMS:
			if (s->count < s->nlit + s->ndist) {
				c = decode(s, io, &s->lit);
				if (c == -2) return Z_OK;
				if (c < 0) return Z_BADDATA;
				if (c < 16) s->lengths[s->count++] = (byte)c;
				else {
					s->sym = (word)c;
					s->state = S_REPEAT;
				}
				break;
			}
			if (s->lengths[256] == 0) return Z_BADDATA;
			c = build(&s->lit, s->lengths, s->nlit);
			if (!usable(&s->lit, c, s->nlit)) return Z_BADDATA;
			c = build(&s->dist, s->lengths + s->nlit, s->ndist);
			if (!usable(&s->dist, c, s->ndist)) return Z_BADDATA;
			s->state = S_LIT;
			break;
		case S_REPEAT: {
			word bits = s->sym == 16 ? 2 : s->sym == 17 ? 3 : 7;
			if (!need(s, io, bits)) return Z_OK;
			word repeat = (s->sym == 18 ? 11 : 3) + take(s, bits);
			byte value = 0;
			if (s->sym == 16) {
				if (s->count == 0) return Z_BADDATA;
				value = s->lengths[s->count - 1];
			}
			if (s->count + repeat > s->nlit + s->ndist) return Z_BADDATA;
			while (repeat-- > 0) s->lengths[s->count++] = value;
			s->state = S_SYMS;
			break;
		}

		case S_PUT:	/* a decoded literal waiting for room */
			if (io->outlen == 0) return Z_OK;
			emit(s, io, (byte)s->sym);
			s->state = S_LIT;
			break;
		case S_LIT:
			c = decode(s, io, &s->lit);
			if (c == -2) return Z_OK;
			if (c < 0) return Z_BADDATA;
			if (c < 256) {
				s->sym = (word)c;
				s->state = S_PUT;
			} else if (c == 256) {
				s->state = s->final ? S_TRAILER : S_BLOCK;
			} else {
				if (c >= 286) return Z_BADDATA;
				s->sym = (word)c - 257;
				s->state = S_LENEXTRA;
			}
			break;
		case S_LENEXTRA:
			if (!need(s, io, lenextra[s->sym])) return Z_OK;
			s->len = lenbase[s->sym] + take(s, lenextra[s->sym]);
			s->state = S_DIST;
			break;
		case S_DIST:
			c = decode(s, io, &s->dist);
			if (c == -2) return Z_OK;
			if (c < 0 || c >= 30) return Z_BADDATA;
			s->sym = (word)c;
			s->state = S_DISTEXTRA;
			break;
		case S_DISTEXTRA:
			if (!need(s, io, distextra[s->sym])) return Z_OK;
			s->back = distbase[s->sym] + take(s, distextra[s->sym]);
			if (s->back > s->have) return Z_BADDATA;
			s->state = S_MATCH;
			break;
		case S_MATCH:
			while (s->len > 0) {
				if (io->outlen == 0) return Z_OK;
				emit(s, io, s->window[(s->wpos - s->back) & 32767u]);
				s->len--;
			}
			s->state = S_LIT;
			break;

		case S_TRAILER:
			if (s->format == F_RAW) {
				s->state = S_DONE;
				break;
			}
			take(s, s->bitcnt & 7);
			s->count = 0;
			s->value = 0;
			s->state = s->format == F_GZIP ? S_CRC : S_ADLER;
			break;
		case S_CRC:	/* little endian: CRC, then length */
		case S_ISIZE:
			while (s->count < 4) {
				if (!need(s, io, 8)) return Z_OK;
				s->value |= take(s, 8) << (s->count * 8);
				s->count++;
			}
			if (s->value != (s->state == S_CRC ? ~s->crc : s->total)) return Z_BADCHECK;
			s->count = 0;
			s->value = 0;
			s->state = s->state == S_CRC ? S_ISIZE : S_DONE;
			break;
		case S_ADLER:	/* big endian */
			while (s->count < 4) {
				if (!need(s, io, 8)) return Z_OK;
				s->value = (s->value << 8) | take(s, 8);
				s->count++;
			}
			if (s->value != ((s->adler_b << 16) | s->adler_a)) return Z_BADCHECK;
			s->state = S_DONE;
			break;
		case S_DONE:
			return Z_END;
		default:
			return s->error;
		}
	}
}

struct zstream *zstream_new (int format) {
	if (format < F_RAW || format > F_GZIP) return NULL;

	struct zstream *s = calloc(1, sizeof *s);
	if (s == NULL) return NULL;
	s->format = format;
	s->state = format == F_GZIP ? S_MAGIC : format == F_ZLIB ? S_ZHEAD : S_BLOCK;
	s->codelen = 1;
	s->crc = s->hcrc = 0xFFFFFFFFu;
	s->adler_a = 1;
	return s;
}

int zstream_run (struct zstream *s, struct zbuf *io) {
	int r = run(s, io);
	if (r < 0) {
		s->error = r;
		s->state = S_ERROR;
	}
	return r;
}

void zstream_free (struct zstream *s) {
	free(s);
}
