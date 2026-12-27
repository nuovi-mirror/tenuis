#include <libsors/reducere.h>

enum {
	S_MAGIC, S_SKIP, S_FLAGS, S_FIXED, S_XLEN, S_EXTRA, S_NAME, S_COMMENT,
	S_HCRC, S_BLOCK, S_SLEN, S_SNLEN, S_STORED, S_COUNTS, S_CLENS, S_SYMS,
	S_REPEAT, S_PUT, S_LIT, S_LENEXTRA, S_DIST, S_DISTEXTRA, S_MATCH, S_CRC,
	S_ISIZE, S_DONE, S_ERROR
};

void gzinit (gzstream *s) {
	s->state = S_MAGIC;
	s->raw = false;
	s->error = 0;
	s->bitbuf = 0;
	s->bitcnt = 0;
	s->code = s->first = s->index = 0;
	s->codelen = 1;
	s->count = 0;
	s->hcrc = 0;
	s->value = 0;
	s->crc = 0;
	s->total = 0;
	s->wpos = 0;
	s->have = 0;
}

/* the state that follows a block */
word __after (const gzstream *s) {
	if (!s->final) return S_BLOCK;
	return s->raw ? S_DONE : S_CRC;	/* raw deflate has no trailer */
}

/* make n bits available (n <= 16); false if input ran out */
bool __need (gzstream *s, word n) {
	while (s->bitcnt < n) {
		if (s->availin == 0) return false;
		s->bitbuf |= (*s->nextin++ & 255) << s->bitcnt;
		s->availin--;
		s->bitcnt += 8;
	}
	return true;
}

word __take (gzstream *s, word n) {
	word v = s->bitbuf & ((1 << n) - 1);
	s->bitbuf = (unsigned word)s->bitbuf >> n;
	s->bitcnt -= n;
	return v;
}

/* one header byte, included in the header CRC; -1 if input ran out */
word __hbyte (gzstream *s) {
	if (!__need(s, 8)) return -1;
	byte c = __take(s, 8);
	s->hcrc = crc32(s->hcrc, &c, 1);
	return c & 255;
}

/* resumable huffdecode: -1 bad code, -2 needs input */
word __sdecode (gzstream *s, const huffman *h) {
	while (s->codelen < 16) {
		if (!__need(s, 1)) return -2;
		s->code |= __take(s, 1);

		word count = h->count[s->codelen];
		if (s->code - s->first < count) {
			word sym = h->symbol[s->index + s->code - s->first];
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

void __emit (gzstream *s, byte c) {
	*s->nextout++ = c;
	s->availout--;
	s->total++;
	s->window[s->wpos] = c;
	s->wpos = (s->wpos + 1) & 32767;
	if (s->have < 32768) s->have++;
}

word __run (gzstream *s, const byte **mark, word *marked) {
	const byte order[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5,
		11, 4, 12, 3, 13, 2, 14, 1, 15};
	word c;

	while (true) {
		switch (s->state) {
		case S_MAGIC:	/* 1f 8b 08 */
			c = __hbyte(s);
			if (c < 0) return REDUCERE_OK;
			if (s->count == 0 && c != 0x1f) return REDUCERE_BADHEADER;
			if (s->count == 1 && c != 0x8b) return REDUCERE_BADHEADER;
			if (s->count == 2 && c != 8) return REDUCERE_BADHEADER;
			if (++s->count == 3) s->state = S_FLAGS;
			break;
		case S_FLAGS:
			c = __hbyte(s);
			if (c < 0) return REDUCERE_OK;
			if (c & 0xe0) return REDUCERE_BADHEADER;
			s->flags = c;
			s->count = 6;	/* mtime, xfl, os */
			s->state = S_SKIP;
			break;
		case S_SKIP:
		case S_EXTRA:
			while (s->count > 0) {
				if (__hbyte(s) < 0) return REDUCERE_OK;
				s->count--;
			}
			s->state = s->state == S_SKIP ? S_FIXED : S_NAME;
			break;
		case S_FIXED:
			s->state = (s->flags & 4) ? S_XLEN : S_NAME;
			break;
		case S_XLEN:	/* count is 0 here, then 1 */
			c = __hbyte(s);
			if (c < 0) return REDUCERE_OK;
			if (s->count == 0) {
				s->value = c;
				s->count = 1;
				break;
			}
			s->count = s->value | (c << 8);
			s->state = S_EXTRA;
			break;
		case S_NAME:
		case S_COMMENT:
			if (s->flags & (s->state == S_NAME ? 8 : 16)) {
				do {
					c = __hbyte(s);
					if (c < 0) return REDUCERE_OK;
				} while (c != 0);
			}
			s->state = s->state == S_NAME ? S_COMMENT : S_HCRC;
			break;
		case S_HCRC:
			if (s->flags & 2) {
				if (!__need(s, 16)) return REDUCERE_OK;
				if (__take(s, 16) != (s->hcrc & 0xffff))
					return REDUCERE_BADCHECK;
			}
			s->state = S_BLOCK;
			break;

		case S_BLOCK:
			if (!__need(s, 3)) return REDUCERE_OK;
			s->final = __take(s, 1);
			c = __take(s, 2);
			if (c == 3) return REDUCERE_BADDATA;
			if (c == 0) {
				__take(s, s->bitcnt);	/* align */
				s->state = S_SLEN;
			}
			else if (c == 1) {
				hufffixed(&s->lit, &s->dist);
				s->state = S_LIT;
			}
			else s->state = S_COUNTS;
			break;
		case S_SLEN:
			if (!__need(s, 16)) return REDUCERE_OK;
			s->len = __take(s, 16);
			s->state = S_SNLEN;
			break;
		case S_SNLEN:
			if (!__need(s, 16)) return REDUCERE_OK;
			if ((s->len ^ 0xffff) != __take(s, 16)) return REDUCERE_BADDATA;
			s->state = S_STORED;
			break;
		case S_STORED:
			while (s->len > 0) {
				if (s->availout == 0 || !__need(s, 8)) return REDUCERE_OK;
				__emit(s, __take(s, 8));
				s->len--;
			}
			s->state = __after(s);
			break;

		case S_COUNTS:
			if (!__need(s, 14)) return REDUCERE_OK;
			s->nlit = __take(s, 5) + 257;
			s->ndist = __take(s, 5) + 1;
			s->ncode = __take(s, 4) + 4;
			if (s->nlit > 286 || s->ndist > 30) return REDUCERE_BADDATA;
			for (word i = 0; i < 19; i++) s->lengths[i] = 0;
			s->count = 0;
			s->state = S_CLENS;
			break;
		case S_CLENS:
			while (s->count < s->ncode) {
				if (!__need(s, 3)) return REDUCERE_OK;
				s->lengths[order[s->count++]] = __take(s, 3);
			}
			if (huffbuild(&s->lit, s->lengths, 19) != 0) return REDUCERE_BADDATA;
			s->count = 0;
			s->state = S_SYMS;
			break;
		case S_SYMS:
			if (s->count < s->nlit + s->ndist) {
				c = __sdecode(s, &s->lit);
				if (c == -2) return REDUCERE_OK;
				if (c < 0) return REDUCERE_BADDATA;
				if (c < 16) s->lengths[s->count++] = c;
				else {
					s->sym = c;
					s->state = S_REPEAT;
				}
				break;
			}
			if (s->lengths[256] == 0) return REDUCERE_BADDATA;
			c = huffbuild(&s->lit, s->lengths, s->nlit);
			if (!__huffok(&s->lit, c, s->nlit)) return REDUCERE_BADDATA;
			c = huffbuild(&s->dist, s->lengths + s->nlit, s->ndist);
			if (!__huffok(&s->dist, c, s->ndist)) return REDUCERE_BADDATA;
			s->state = S_LIT;
			break;
		case S_REPEAT: {
			word bits = s->sym == 16 ? 2 : s->sym == 17 ? 3 : 7;
			if (!__need(s, bits)) return REDUCERE_OK;
			word repeat = (s->sym == 18 ? 11 : 3) + __take(s, bits);
			word value = 0;
			if (s->sym == 16) {
				if (s->count == 0) return REDUCERE_BADDATA;
				value = s->lengths[s->count - 1];
			}
			if (s->count + repeat > s->nlit + s->ndist) return REDUCERE_BADDATA;
			while (repeat-- > 0) s->lengths[s->count++] = value;
			s->state = S_SYMS;
			break;
		}

		case S_PUT:	/* a decoded literal waiting for room */
			if (s->availout == 0) return REDUCERE_OK;
			__emit(s, s->sym);
			s->state = S_LIT;
			break;
		case S_LIT:
			c = __sdecode(s, &s->lit);
			if (c == -2) return REDUCERE_OK;
			if (c < 0) return REDUCERE_BADDATA;
			if (c < 256) {
				s->sym = c;
				s->state = S_PUT;
			}
			else if (c == 256) s->state = __after(s);
			else {
				if (c >= 286) return REDUCERE_BADDATA;
				s->sym = c - 257;
				s->state = S_LENEXTRA;
			}
			break;
		case S_LENEXTRA:
			if (!__need(s, __lenextra[s->sym])) return REDUCERE_OK;
			s->len = __lenbase[s->sym] + __take(s, __lenextra[s->sym]);
			s->state = S_DIST;
			break;
		case S_DIST:
			c = __sdecode(s, &s->dist);
			if (c == -2) return REDUCERE_OK;
			if (c < 0) return REDUCERE_BADDATA;
			s->sym = c;
			s->state = S_DISTEXTRA;
			break;
		case S_DISTEXTRA:
			if (!__need(s, __distextra[s->sym])) return REDUCERE_OK;
			s->back = __distbase[s->sym] + __take(s, __distextra[s->sym]);
			if (s->back > s->have) return REDUCERE_BADDATA;
			s->state = S_MATCH;
			break;
		case S_MATCH:
			while (s->len > 0) {
				if (s->availout == 0) return REDUCERE_OK;
				__emit(s, s->window[(s->wpos - s->back) & 32767]);
				s->len--;
			}
			s->state = S_LIT;
			break;

		case S_CRC:
			__take(s, s->bitcnt & 7);
			/* fold in this call's output before comparing */
			s->crc = crc32(s->crc, *mark, *marked - s->availout);
			*mark = s->nextout;
			*marked = s->availout;
			s->count = 0;
			s->value = 0;
			s->state = S_ISIZE;
			break;
		case S_ISIZE:	/* 8 trailer bytes: CRC, then length */
			while (s->count < 8) {
				if (!__need(s, 8)) return REDUCERE_OK;
				s->value |= __take(s, 8) << ((s->count & 3) * 8);
				s->count++;
				if (s->count == 4) {
					if (s->value != s->crc) return REDUCERE_BADCHECK;
					s->value = 0;
				}
			}
			if (s->value != s->total) return REDUCERE_BADCHECK;
			s->state = S_DONE;
			break;
		case S_DONE:
			return REDUCERE_END;
		default:
			return s->error;
		}
	}
}

word gzpush (gzstream *s) {
	const byte *mark = s->nextout;
	word marked = s->availout;

	word r = __run(s, &mark, &marked);

	if (!s->raw && s->state < S_CRC)
		s->crc = crc32(s->crc, mark, marked - s->availout);

	if (r < 0) {
		s->error = r;
		s->state = S_ERROR;
	}
	return r;
}

/* shared by inflate and gunzip, so neither is safe to call concurrently */
gzstream __oneshot;

void __setbuffers (const byte *in, word inlen, byte *out, word outsize) {
	__oneshot.nextin = in;
	__oneshot.availin = inlen;
	__oneshot.nextout = out;
	__oneshot.availout = outsize;
}

/* all input and output space was given at once, so a pause is a failure */
word __stopped (const gzstream *s) {
	if (s->availout == 0 && (s->availin != 0 || s->state == S_PUT
			|| s->state == S_MATCH))
		return REDUCERE_NOSPACE;
	return REDUCERE_TRUNCATED;
}

word inflate (byte *out, word outsize, const byte *in, word inlen,
		word *outlen, word *used) {
	gzinit(&__oneshot);
	__oneshot.raw = true;
	__oneshot.state = S_BLOCK;
	__setbuffers(in, inlen, out, outsize);

	word r = gzpush(&__oneshot);
	*outlen = outsize - __oneshot.availout;

	if (r < 0) return r;
	if (r != REDUCERE_END) return __stopped(&__oneshot);

	*used = inlen - __oneshot.availin;
	return REDUCERE_OK;
}

word gunzip (byte *out, word outsize, const byte *in, word inlen, word *outlen) {
	__setbuffers(in, inlen, out, outsize);
	*outlen = 0;

	do {
		gzinit(&__oneshot);
		word r = gzpush(&__oneshot);
		*outlen = outsize - __oneshot.availout;

		if (r < 0) return r;
		if (r != REDUCERE_END) return __stopped(&__oneshot);
	} while (__oneshot.availin > 0);

	return REDUCERE_OK;
}
