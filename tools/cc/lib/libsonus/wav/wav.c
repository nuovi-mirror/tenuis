#include <libsonus/wav.h>

/* chunk ids, as read little endian */
#define WAV_ID_RIFF 0x46464952
#define WAV_ID_WAVE 0x45564157
#define WAV_ID_FMT 0x20746D66
#define WAV_ID_DATA 0x61746164

/* reader states */
#define WAV_RIFF 0		/* the 12 byte file header */
#define WAV_CHUNK 1		/* an 8 byte chunk header */
#define WAV_FMT 2		/* the start of the fmt chunk */
#define WAV_SKIP 3
#define WAV_DATA 4
#define WAV_DONE 5
#define WAV_BAD 6

word wav_get16 (byte *p) { return (word)p[0] | ((word)p[1] << 8); }
word wav_get32 (byte *p) { return wav_get16(p) | (wav_get16(p + 2) << 16); }

void wav_put16 (byte *p, word v) {
	p[0] = (byte)v;
	p[1] = (byte)(v >> 8);
}

void wav_put32 (byte *p, word v) {
	wav_put16(p, v);
	wav_put16(p + 2, v >> 16);
}

/* the format of a fmt chunk, or 0 if unsupported */
word wav_kind (byte *p, word size) {
	word tag, rate, block, bits;

	if (size < 16) return(0);

	tag = wav_get16(p);
	/* WAVE_FORMAT_EXTENSIBLE: the real tag starts the subformat */
	if (tag == 0xFFFE && size >= 40) tag = wav_get16(p + 24);
	rate = wav_get32(p + 4);
	block = wav_get16(p + 12);
	bits = wav_get16(p + 14);

	if (tag != 1 || wav_get16(p + 2) != 2) return(0);
	if (rate == 44100 && bits == 16 && block == 4) return(AFMT_CD);
	if (rate == 96000 && bits == 24 && block == 6) return(AFMT_S24LE_96K);
	if (rate == 48000 && bits == 32 && block == 8) return(AFMT_S32LE_48K);
	if (rate == 48000 && bits == 24 && block == 6) return(AFMT_S24LE_48K);
	return(0);
}

/* walk the chunks, giving the format and where the samples are */
bool, word, word, word wav_parse (byte *src, word srcsize) {
	word pos, size, kind, start, len;

	if (src == null || srcsize < 12) return(false, 0, 0, 0);
	if (wav_get32(src) != WAV_ID_RIFF || wav_get32(src + 8) != WAV_ID_WAVE) return(false, 0, 0, 0);

	kind = 0;
	start = 0;
	len = 0;
	pos = 12;
	while (pos <= srcsize - 8) {
		size = wav_get32(src + pos + 4);
		/* truncated, or over 2 GiB */
		if (size < 0 || size > srcsize - pos - 8) return(false, 0, 0, 0);

		if (wav_get32(src + pos) == WAV_ID_FMT)
			kind = wav_kind(src + pos + 8, size);
		else if (wav_get32(src + pos) == WAV_ID_DATA) {
			start = pos + 8;
			len = size;
		}

		if (kind != 0 && start != 0) break;

		/* chunks are padded to an even length */
		pos += 8 + size + (size & 1);
	}

	if (kind == 0 || start == 0) return(false, 0, 0, 0);
	if (len % (kind == AFMT_CD ? 4 : kind == AFMT_S32LE_48K ? 8 : 6) != 0) return(false, 0, 0, 0);
	return(true, kind, start, len);
}

bool, word wavfmt (byte *src, word srcsize) {
	bool ok;
	word kind, start, len;

	ok, kind, start, len = wav_parse(src, srcsize);
	return(ok, kind);
}

bool, word wavtoraw (byte *src, word srcsize, byte *dst, word dstsize) {
	bool ok;
	word kind, start, len, i;

	ok, kind, start, len = wav_parse(src, srcsize);
	if (!ok) return(false, 0);
	if (dst == null) return(true, len);
	if (dstsize < len) return(false, 0);

	for (i = 0; i < len; i++) dst[i] = src[start + i];
	return(true, len);
}

/* bytes per frame, or 0 for an unsupported format */
word wav_block (word fmt) {
	if (fmt == AFMT_CD) return(4);
	if (fmt == AFMT_S24LE_96K) return(6);
	if (fmt == AFMT_S32LE_48K) return(8);
	if (fmt == AFMT_S24LE_48K) return(6);
	return(0);
}

void wav_header (byte *dst, word fmt, word datasize) {
	word rate, block;

	rate = fmt == AFMT_CD ? 44100 : fmt == AFMT_S24LE_96K ? 96000 : 48000;
	block = wav_block(fmt);

	wav_put32(dst, WAV_ID_RIFF);
	/* all ones marks an unknown size */
	wav_put32(dst + 4, datasize < 0 ? -1 : datasize + 36);
	wav_put32(dst + 8, WAV_ID_WAVE);
	wav_put32(dst + 12, WAV_ID_FMT);
	wav_put32(dst + 16, 16);
	wav_put16(dst + 20, 1);		/* PCM */
	wav_put16(dst + 22, 2);		/* channels */
	wav_put32(dst + 24, rate);
	wav_put32(dst + 28, rate * block);
	wav_put16(dst + 32, block);
	wav_put16(dst + 34, block * 4);	/* bits */
	wav_put32(dst + 36, WAV_ID_DATA);
	wav_put32(dst + 40, datasize);
}

bool, word rawtowav (word fmt, byte *src, word srcsize, byte *dst, word dstsize) {
	word block, i;

	block = wav_block(fmt);
	if (block == 0) return(false, 0);
	if (srcsize < 0 || srcsize > 0x7FFFFFFF - 44) return(false, 0);
	if (srcsize % block != 0) return(false, 0);
	if (dst == null) return(true, srcsize + 44);
	if (dstsize < srcsize + 44) return(false, 0);
	if (src == null && srcsize != 0) return(false, 0);

	wav_header(dst, fmt, srcsize);
	for (i = 0; i < srcsize; i++) dst[44 + i] = src[i];
	return(true, srcsize + 44);
}

void wavtoraw_init (struct wavtoraw *s) {
	s->state = WAV_RIFF;
	s->fmt = 0;
	s->left = 0;
	s->skip = 0;
	s->fill = 0;
	s->total = 0;
}

/* act on a header which is now complete in hold */
void wav_advance (struct wavtoraw *s) {
	word size;

	if (s->state == WAV_RIFF)
		s->state = wav_get32(s->hold) == WAV_ID_RIFF && wav_get32(s->hold + 8) == WAV_ID_WAVE ? WAV_CHUNK : WAV_BAD;
	else if (s->state == WAV_FMT) {
		s->fmt = wav_kind(s->hold, s->fill);
		s->left = s->skip;
		s->state = s->fmt == 0 ? WAV_BAD : s->left ? WAV_SKIP : WAV_CHUNK;
	} else {
		size = wav_get32(s->hold + 4);
		if (wav_get32(s->hold) == WAV_ID_DATA) {
			/* -1: runs to the end of the stream */
			if (s->fmt == 0 || size < -1 || (size >= 0 && size % wav_block(s->fmt) != 0)) s->state = WAV_BAD;
			else s->state = size ? WAV_DATA : WAV_DONE;

			s->left = size;
		} else if (size < 0 || size > 0x7FFFFFFE) s->state = WAV_BAD;
		else if (wav_get32(s->hold) == WAV_ID_FMT) {
			s->left = size < 40 ? size : 40;
			s->skip = size + (size & 1) - s->left;
			s->state = size < 16 ? WAV_BAD : WAV_FMT;
		} else {
			s->left = size + (size & 1);
			s->state = s->left ? WAV_SKIP : WAV_CHUNK;
		}
	}

	s->fill = 0;
}

bool, word, word wavtoraw_push (struct wavtoraw *s, byte *src, word srcsize, byte *dst, word dstsize) {
	word used, out, want;

	if (s == null || s->state == WAV_BAD || srcsize < 0 || dstsize < 0) return(false, 0, 0);
	if ((src == null && srcsize != 0) || (dst == null && dstsize != 0)) return(false, 0, 0);

	used = 0;
	out = 0;
	while (used < srcsize && s->state != WAV_BAD) {
		if (s->state == WAV_DATA) {
			if (out >= dstsize) break;
			dst[out++] = src[used++];
			s->total++;
			if (s->left > 0 && --s->left == 0) s->state = WAV_DONE;
		} else if (s->state == WAV_DONE)
			used = srcsize;		/* ignore what follows */
		else if (s->state == WAV_SKIP) {
			used++;
			if (--s->left == 0) s->state = WAV_CHUNK;
		} else {
			s->hold[s->fill++] = src[used++];
			want = s->state == WAV_RIFF ? 12 : s->state == WAV_CHUNK ? 8 : s->left;
			if (s->fill == want) wav_advance(s);
		}
	}

	if (s->state == WAV_BAD) return(false, 0, 0);
	return(true, used, out);
}

bool, word wavtoraw_flush (struct wavtoraw *s, byte *dst, word dstsize) {
	if (s == null) return(false, 0);
	if (s->state == WAV_DONE) return(true, 0);
	if (s->state == WAV_DATA && s->left == -1 && s->total % wav_block(s->fmt) == 0) return(true, 0);

	s->state = WAV_BAD;
	return(false, 0);
}

void rawtowav_init (struct rawtowav *s, word fmt, word datasize) {
	word block;

	block = wav_block(fmt);
	s->fmt = fmt;
	s->datasize = datasize;
	s->total = 0;
	s->sent = 0;

	if (block == 0 || datasize < -1 || datasize > 0x7FFFFFFF - 44 || (datasize >= 0 && datasize % block != 0)) s->fmt = 0;
	else wav_header(s->header, fmt, datasize);
}

bool, word, word rawtowav_push (struct rawtowav *s, byte *src, word srcsize, byte *dst, word dstsize) {
	word used, out, max;

	if (s == null || s->fmt == 0 || srcsize < 0 || dstsize < 0) return(false, 0, 0);
	if ((src == null && srcsize != 0) || (dst == null && dstsize != 0)) return(false, 0, 0);

	max = s->datasize >= 0 ? s->datasize : 0x7FFFFFFF - 44;
	if (srcsize > max - s->total) {
		s->fmt = 0;
		return(false, 0, 0);
	}

	used = 0;
	out = 0;
	while (s->sent < 44 && out < dstsize) dst[out++] = s->header[s->sent++];
	if (s->sent == 44) while (used < srcsize && out < dstsize) dst[out++] = src[used++];

	s->total += used;
	return(true, used, out);
}

bool, word rawtowav_flush (struct rawtowav *s, byte *dst, word dstsize) {
	bool ok;
	word used, out;

	if (s == null || s->fmt == 0) return(false, 0);
	if (s->total % wav_block(s->fmt) != 0 || (s->datasize >= 0 && s->total != s->datasize)) {
		s->fmt = 0;
		return(false, 0);
	}

	/* an empty stream still has a header */
	ok, used, out = rawtowav_push(s, null, 0, dst, dstsize);
	return(ok, out);
}

bool, word rawtowav_header (struct rawtowav *s, byte *dst, word dstsize) {
	if (s == null || s->fmt == 0 || dst == null || dstsize < 44) return(false, 0);

	wav_header(dst, s->fmt, s->total);
	return(true, 44);
}
