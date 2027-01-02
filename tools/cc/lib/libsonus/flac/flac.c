#include <libsonus/flac.h>

/* reader states */
#define FLAC_MAGIC 0		/* "fLaC" */
#define FLAC_BLOCK 1		/* a 4 byte metadata header */
#define FLAC_INFO 2		/* STREAMINFO */
#define FLAC_SKIP 3
#define FLAC_AUDIO 4
#define FLAC_DONE 5
#define FLAC_BAD 6

/* the next n bits of the frame, most significant first */
word _flac_bits (struct flactowav *s, word n) {
	word v, room, take;

	if (n > s->end - s->bit) { s->more = true; s->bit = s->end; return(0); }

	v = 0;
	while (n > 0) {
		room = 8 - (s->bit & 7);
		take = n < room ? n : room;
		v = (v << take) | (((word)s->buf[s->bit >> 3] >> (room - take)) & ((1 << take) - 1));
		s->bit += take;
		n -= take;
	}

	return(v);
}

word _flac_sbits (struct flactowav *s, word n) {
	if (n == 0) return(0);
	return((_flac_bits(s, n) << (32 - n)) >> (32 - n));
}

/* count zeros up to the next one bit */
word _flac_unary (struct flactowav *s) {
	word n, rest;

	n = 0;
	while (s->bit < s->end) {
		rest = (word)s->buf[s->bit >> 3] & (0xFF >> (s->bit & 7));
		if (rest == 0) {
			n += 8 - (s->bit & 7);
			s->bit += 8 - (s->bit & 7);
			continue;
		}

		while (_flac_bits(s, 1) == 0) n++;
		return(n);
	}

	s->more = true;
	return(0);
}

void _flac_residual (struct flactowav *s, word *x, word order) {
	word method, plen, porder, psize, p, i, k, end, raw, q, u;

	method = _flac_bits(s, 2);
	plen = method ? 5 : 4;
	porder = _flac_bits(s, 4);
	psize = s->bs >> porder;
	if (method > 1 || (psize << porder) != s->bs || psize < order) { s->bad = true; return; }

	i = order;
	for (p = 0; p < (1 << porder); p++) {
		k = _flac_bits(s, plen);
		end = (p + 1) * psize;
		if (k == (1 << plen) - 1) {		/* escape: raw values */
			raw = _flac_bits(s, 5);
			while (i < end) x[i++] = _flac_sbits(s, raw);
		} else {
			while (i < end && !s->more) {	/* Rice code */
				q = _flac_unary(s);
				if (q > (0x7FFFFFFF >> k)) { s->bad = true; return; }
				u = (q << k) | _flac_bits(s, k);
				x[i++] = (u >> 1) ^ (0 - (u & 1));
			}
		}

		if (s->more) return;
	}
}

void _flac_subframe (struct flactowav *s, word *x, word bps) {
	word type, wasted, order, shift, prec, i, j;
	word coef[32];
	dword pred;

	if (_flac_bits(s, 1)) s->bad = true;
	type = _flac_bits(s, 6);
	wasted = 0;
	if (_flac_bits(s, 1)) wasted = _flac_unary(s) + 1;
	if (wasted < 0 || wasted >= bps) s->bad = true;
	if (s->bad || s->more) return;
	bps -= wasted;

	if (type == 0) {				/* constant */
		j = _flac_sbits(s, bps);
		for (i = 0; i < s->bs; i++) x[i] = j;
	} else if (type == 1) {				/* verbatim */
		for (i = 0; i < s->bs; i++) x[i] = _flac_sbits(s, bps);
	} else {
		order = 0;
		shift = 0;
		if (type >= 8 && type <= 12) order = type - 8;
		else if (type >= 32) order = type - 31;
		else s->bad = true;
		if (order > s->bs) s->bad = true;
		if (s->bad) return;

		for (i = 0; i < order; i++) x[i] = _flac_sbits(s, bps);	/* warm-up */

		if (type >= 32) {			/* LPC */
			prec = _flac_bits(s, 4) + 1;
			shift = _flac_sbits(s, 5);
			if (prec == 16 || shift < 0) { s->bad = true; return; }
			for (i = 0; i < order; i++) coef[i] = _flac_sbits(s, prec);
		} else {
			/* the fixed predictors */
			for (i = 0; i < 4; i++) coef[i] = 0;
			if (order == 1) coef[0] = 1;
			else if (order == 2) { coef[0] = 2; coef[1] = -1; }
			else if (order == 3) { coef[0] = 3; coef[1] = -3; coef[2] = 1; }
			else if (order == 4) { coef[0] = 4; coef[1] = -6; coef[2] = 4; coef[3] = -1; }
		}

		_flac_residual(s, x, order);
		if (s->bad || s->more) return;

		for (i = order; i < s->bs; i++) {
			pred = (dword)0;
			for (j = 0; j < order; j++) pred += (dword)coef[j] * (dword)x[i - 1 - j];
			x[i] += (word)(pred >> shift);
		}
	}

	if (wasted) for (i = 0; i < s->bs; i++) x[i] = x[i] << wasted;
}

word _flac_crc8 (struct flactowav *s, word from, word to) {
	word crc, i;

	crc = 0;
	for (i = from; i < to; i++) crc = s->crc8[crc ^ (word)s->buf[i]];
	return(crc);
}

word _flac_crc16 (struct flactowav *s, word from, word to) {
	word crc, i;

	crc = 0;
	for (i = from; i < to; i++) crc = ((crc << 8) & 0xFFFF) ^ s->crc16[(crc >> 8) ^ (word)s->buf[i]];
	return(crc);
}

/* the block size and the rest of a frame header */
word _flac_frameheader (struct flactowav *s) {
	word bscode, srcode, assign, depth, x, mask, rate, crc, bps;

	rate = s->fmt == AFMT_CD ? 44100 : s->fmt == AFMT_S24LE_96K ? 96000 : 48000;
	bps = s->fmt == AFMT_CD ? 16 : 24;

	if (_flac_bits(s, 15) != 0x7FFC) s->bad = true;
	_flac_bits(s, 1);		/* blocking strategy */
	bscode = _flac_bits(s, 4);
	srcode = _flac_bits(s, 4);
	assign = _flac_bits(s, 4);
	depth = _flac_bits(s, 3);
	if (_flac_bits(s, 1)) s->bad = true;

	/* the frame or sample number, coded like UTF-8 */
	x = _flac_bits(s, 8);
	if (x & 0x80) {
		if ((x & 0xC0) == 0x80 || x == 0xFF) s->bad = true;
		for (mask = 0x40; x & mask; mask = mask >> 1)
			if ((_flac_bits(s, 8) & 0xC0) != 0x80 && !s->more) s->bad = true;
	}

	s->bs = 0;
	if (bscode == 1) s->bs = 192;
	else if (bscode >= 2 && bscode <= 5) s->bs = 576 << (bscode - 2);
	else if (bscode == 6) s->bs = _flac_bits(s, 8) + 1;
	else if (bscode == 7) s->bs = _flac_bits(s, 16) + 1;
	else if (bscode >= 8) s->bs = 256 << (bscode - 8);
	if (s->bs < 1 || s->bs > FLAC_MAXBLOCK) s->bad = true;

	if (srcode == 9 && rate != 44100) s->bad = true;
	else if (srcode == 10 && rate != 48000) s->bad = true;
	else if (srcode == 11 && rate != 96000) s->bad = true;
	else if (srcode == 12) { if (_flac_bits(s, 8) * 1000 != rate) s->bad = true; }
	else if (srcode == 13) { if (_flac_bits(s, 16) != rate) s->bad = true; }
	else if (srcode == 14) { if (_flac_bits(s, 16) * 10 != rate) s->bad = true; }
	else if (srcode != 0 && srcode != 9 && srcode != 10 && srcode != 11) s->bad = true;

	/* two channels: independent, left/side, side/right or mid/side */
	if (assign != 1 && (assign < 8 || assign > 10)) s->bad = true;
	if (depth != 0 && depth != (bps == 16 ? 4 : 6)) s->bad = true;

	crc = _flac_crc8(s, s->start, s->bit >> 3);
	if (_flac_bits(s, 8) != crc) s->bad = true;

	return(assign);
}

/* decode the frame at start. false if more input is needed, or if bad */
bool _flac_frame (struct flactowav *s) {
	word assign, bps, crc, i, side, mid;
	word *l, *r;

	s->bit = s->start * 8;
	s->end = s->fill * 8;
	s->more = false;
	s->bad = false;
	l = s->pcm;
	r = s->pcm + FLAC_MAXBLOCK;
	bps = s->fmt == AFMT_CD ? 16 : 24;

	assign = _flac_frameheader(s);
	/* a short read leaves zeros behind, so look at more first */
	if (s->more) { s->bad = false; return(false); }
	if (s->bad) return(false);

	/* the side channel has one extra bit */
	_flac_subframe(s, l, assign == 9 ? bps + 1 : bps);
	if (!s->more && !s->bad) _flac_subframe(s, r, assign == 8 || assign == 10 ? bps + 1 : bps);
	if (s->more) { s->bad = false; return(false); }
	if (s->bad) return(false);

	s->bit = (s->bit + 7) & ~7;
	crc = _flac_crc16(s, s->start, s->bit >> 3);
	i = _flac_bits(s, 16);
	if (s->more) return(false);
	if (i != crc || (s->left >= 0 && s->bs > s->left)) { s->bad = true; return(false); }

	if (assign == 8) for (i = 0; i < s->bs; i++) r[i] = l[i] - r[i];		/* left/side */
	else if (assign == 9) for (i = 0; i < s->bs; i++) l[i] += r[i];		/* side/right */
	else if (assign == 10) for (i = 0; i < s->bs; i++) {			/* mid/side */
		side = r[i];
		mid = l[i] * 2 + (side & 1);
		l[i] = (mid + side) >> 1;
		r[i] = (mid - side) >> 1;
	}

	s->start = s->bit >> 3;
	if (s->left > 0) s->left -= s->bs;
	return(true);
}

/* one sample of each channel, little endian */
void _flac_pack (struct flactowav *s) {
	word size, c, i, v;

	size = s->fmt == AFMT_CD ? 2 : 3;
	for (c = 0; c < 2; c++) {
		v = s->pcm[c * FLAC_MAXBLOCK + s->pos];
		for (i = 0; i < size; i++) s->out[c * size + i] = (byte)(v >> (i * 8));
	}

	s->pos++;
	s->outfill = size * 2;
	s->outsent = 0;
}

void _flac_streaminfo (struct flactowav *s) {
	word rate, channels, bps, total, block;
	byte *h;

	h = s->hold;
	rate = ((word)h[10] << 12) | ((word)h[11] << 4) | ((word)h[12] >> 4);
	channels = (((word)h[12] >> 1) & 7) + 1;
	bps = ((((word)h[12] & 1) << 4) | ((word)h[13] >> 4)) + 1;
	total = ((word)h[14] << 24) | ((word)h[15] << 16) | ((word)h[16] << 8) | (word)h[17];

	if (channels == 2 && rate == 44100 && bps == 16) s->fmt = AFMT_CD;
	else if (channels == 2 && rate == 96000 && bps == 24) s->fmt = AFMT_S24LE_96K;
	else if (channels == 2 && rate == 48000 && bps == 24) s->fmt = AFMT_S24LE_48K;
	else { s->state = FLAC_BAD; return; }

	/* the WAV must stay under 2 GiB */
	block = wav_block(s->fmt);
	if (((word)h[13] & 15) != 0 || total < 0 || total > (0x7FFFFFFF - 44) / block) {
		s->state = FLAC_BAD;
		return;
	}

	/* 0 means unknown */
	s->left = total ? total : -1;
	wav_header(s->header, s->fmt, total ? total * block : -1);
}

/* take one byte of what comes before the first frame */
void _flac_meta (struct flactowav *s, byte c) {
	if (s->state == FLAC_SKIP) s->want--;
	else {
		s->hold[s->fill++] = c;
		if (--s->want > 0) return;

		if (s->state == FLAC_MAGIC) {
			if (s->hold[0] != 'f' || s->hold[1] != 'L' || s->hold[2] != 'a' || s->hold[3] != 'C') {
				s->state = FLAC_BAD;
				return;
			}
			s->state = FLAC_BLOCK;
			s->want = 4;
			s->fill = 0;
			return;
		}

		if (s->state == FLAC_BLOCK) {
			s->last = (word)s->hold[0] >> 7;
			s->want = ((word)s->hold[1] << 16) | ((word)s->hold[2] << 8) | (word)s->hold[3];
			s->fill = 0;

			/* STREAMINFO comes first, and only once */
			if (((word)s->hold[0] & 127) == 0) {
				s->state = s->fmt == 0 && s->want == 34 ? FLAC_INFO : FLAC_BAD;
				return;
			}
			if (s->fmt == 0) { s->state = FLAC_BAD; return; }

			s->state = FLAC_SKIP;
			if (s->want > 0) return;
		} else {
			_flac_streaminfo(s);
			if (s->state == FLAC_BAD) return;
		}
	}

	if (s->want > 0) return;

	/* the block is over */
	s->state = s->last ? FLAC_AUDIO : FLAC_BLOCK;
	s->want = 4;
	s->fill = 0;
}

void flactowav_init (struct flactowav *s) {
	word i, j, c;

	s->state = FLAC_MAGIC;
	s->fmt = 0;
	s->left = -1;
	s->last = 0;
	s->want = 4;
	s->fill = 0;
	s->start = 0;
	s->hsent = 0;
	s->bs = 0;
	s->pos = 0;
	s->outfill = 0;
	s->outsent = 0;

	for (i = 0; i < 256; i++) {
		c = i;
		for (j = 0; j < 8; j++) c = c & 0x80 ? ((c << 1) ^ 0x07) & 0xFF : (c << 1) & 0xFF;
		s->crc8[i] = c;

		c = i << 8;
		for (j = 0; j < 8; j++) c = c & 0x8000 ? ((c << 1) ^ 0x8005) & 0xFFFF : (c << 1) & 0xFFFF;
		s->crc16[i] = c;
	}
}

bool, word, word flactowav_push (struct flactowav *s, byte *src, word srcsize, byte *dst, word dstsize) {
	word used, out, n, i;

	if (s == null || s->state == FLAC_BAD || srcsize < 0 || dstsize < 0) return(false, 0, 0);
	if ((src == null && srcsize != 0) || (dst == null && dstsize != 0)) return(false, 0, 0);

	used = 0;
	out = 0;
	while (s->state != FLAC_BAD) {
		if (s->state < FLAC_AUDIO) {
			if (used >= srcsize) break;
			_flac_meta(s, src[used++]);
			continue;
		}

		while (s->hsent < 44 && out < dstsize) dst[out++] = s->header[s->hsent++];
		if (s->hsent < 44) break;

		while (s->outsent < s->outfill && out < dstsize) dst[out++] = s->out[s->outsent++];
		if (s->outsent < s->outfill) break;
		if (s->pos < s->bs) { _flac_pack(s); continue; }

		if (s->left == 0) s->state = FLAC_DONE;
		if (s->state == FLAC_DONE) {
			used = srcsize;		/* ignore what follows */
			break;
		}
		if (out >= dstsize) break;

		if (_flac_frame(s)) { s->pos = 0; continue; }
		s->bs = 0;
		s->pos = 0;
		if (s->bad) { s->state = FLAC_BAD; break; }

		/* the frame is incomplete: buffer more and try again */
		if (used >= srcsize) break;
		n = srcsize - used;
		if (n > FLAC_BUFSIZE - s->fill && s->start > 0) {
			for (i = s->start; i < s->fill; i++) s->buf[i - s->start] = s->buf[i];
			s->fill -= s->start;
			s->start = 0;
		}
		if (n > FLAC_BUFSIZE - s->fill) n = FLAC_BUFSIZE - s->fill;
		if (n == 0) { s->state = FLAC_BAD; break; }	/* too big */
		for (i = 0; i < n; i++) s->buf[s->fill++] = src[used++];
	}

	if (s->state == FLAC_BAD) return(false, 0, 0);
	return(true, used, out);
}

/* writes nothing: push with no input until it gives nothing, then flush */
bool, word flactowav_flush (struct flactowav *s, byte *dst, word dstsize) {
	if (s == null || s->state == FLAC_BAD) return(false, 0);
	if (s->state < FLAC_AUDIO || s->hsent < 44) return(false, 0);
	if (s->outsent < s->outfill || s->pos < s->bs) return(false, 0);

	/* a known length must be reached; else end between frames */
	if (s->left > 0 || (s->left < 0 && s->start != s->fill)) return(false, 0);

	return(true, 0);
}
