word aconv_s16 (byte *p) { return((((word)p[1] << 24) | ((word)p[0] << 16)) >> 16); }
word aconv_s24 (byte *p) { return(((word)p[2] << 24) | ((word)p[1] << 16) | ((word)p[0] << 8)); }

/* one 44100 -> 48000 output frame, from hold and the frame at next */
void aconv_cd (struct aconv *s, word next, word *dst) {
	word c, a, b, v;

	for (c = 0; c < 2; c++) {
		a = aconv_s16(s->hold + c * 2);
		b = aconv_s16(s->hold + next + c * 2);
		v = a * (160 - s->frac) + b * s->frac;
		/* v * 65536 / 160, without overflowing */
		dst[c] = v * 409 + v * 3 / 5;
	}
}

/* each output frame advances 147/160 of an input frame */
void aconv_step (struct aconv *s) {
	word i;

	s->frac += 147;
	if (s->frac < 160) return;

	s->frac -= 160;
	s->fill -= 4;

	for (i = 0; i < s->fill; i++) s->hold[i] = s->hold[i + 4];
}

/* already 48000 Hz 32 bit: only the byte order differs */
void aconv_48k (struct aconv *s, word *dst) {
	word c;
	byte *p;

	for (c = 0; c < 2; c++) {
		p = s->hold + c * 4;
		dst[c] = (word)p[0] | ((word)p[1] << 8) | ((word)p[2] << 16) | ((word)p[3] << 24);
	}
}

/* one 96000 -> 48000 output frame */
void aconv_96k (struct aconv *s, word *dst) {
	word c;

	for (c = 0; c < 2; c++)
		dst[c] = (aconv_s24(s->hold + c * 3) >> 1) + (aconv_s24(s->hold + 6 + c * 3) >> 1);
}

/* already 48000 Hz: widen 24 bit to a word */
void aconv_48k24 (struct aconv *s, word *dst) {
	word c;

	for (c = 0; c < 2; c++) dst[c] = aconv_s24(s->hold + c * 3);
}

void aconv_init (struct aconv *s, word fmt, word fmtto) {
	s->fmt = fmt;
	s->fmtto = fmtto;
	s->frac = 0;
	s->fill = 0;
}

bool aconv_valid (struct aconv *s) {
	return(s->fmtto == AFMT_SONUS && (s->fmt == AFMT_CD || s->fmt == AFMT_S24LE_96K
		|| s->fmt == AFMT_S32LE_48K || s->fmt == AFMT_S24LE_48K));
}

bool, word, word aconv_push (struct aconv *s, byte *src, word srcsize, byte *dst, word dstsize) {
	word need, used, out;

	if (s == null || !aconv_valid(s) || srcsize < 0 || dstsize < 0) return(false, 0, 0);
	if ((src == null && srcsize != 0) || (dst == null && dstsize != 0)) return(false, 0, 0);

	/* two frames, or one if not resampling */
	need = s->fmt == AFMT_CD ? 8 : s->fmt == AFMT_S24LE_96K ? 12 :
		s->fmt == AFMT_S24LE_48K ? 6 : 8;
	used = 0;
	out = 0;

	for (;;) {
		while (s->fill < need && used < srcsize) s->hold[s->fill++] = src[used++];
		if (s->fill < need || dstsize - out < 8) break;

		if (s->fmt == AFMT_CD) {
			aconv_cd(s, 4, (word *)(dst + out));
			aconv_step(s);
		} else if (s->fmt == AFMT_S32LE_48K) {
			aconv_48k(s, (word *)(dst + out));
			s->fill = 0;
		} else if (s->fmt == AFMT_S24LE_48K) {
			aconv_48k24(s, (word *)(dst + out));
			s->fill = 0;
		} else {
			aconv_96k(s, (word *)(dst + out));
			s->fill = 0;
		}

		out += 8;
	}

	return(true, used, out);
}

bool, word aconv_flush (struct aconv *s, byte *dst, word dstsize) {
	word out, next;

	if (s == null || !aconv_valid(s) || dstsize < 0) return false, 0;
	if (dst == null && dstsize != 0) return false, 0;

	if (s->fmt == AFMT_S32LE_48K || s->fmt == AFMT_S24LE_48K) {
		/* whole frames leave as they arrive */
		if (s->fill != 0) return false, 0;
		return true, 0;
	}

	if (s->fmt != AFMT_CD) {
		/* an odd last frame is dropped */
		if (s->fill % 6 != 0) return false, 0;
		return true, 0;
	}

	if (s->fill % 4 != 0) return false, 0;

	out = 0;
	while (s->fill / 4 * 160 - s->frac >= 147 && dstsize - out >= 8) {
		next = s->fill > 4 ? 4 : 0;	/* hold the last frame */
		aconv_cd(s, next, (word *)(dst + out));
		aconv_step(s);
		out += 8;
	}

	return(true, out);
}

bool, word aconv (word fmt, word fmtto, byte *src, word srcsize, byte *dst, word dstsize) {
	word size, frames, count, used, out, tail;
	struct aconv s;
	bool ok;

	if (fmtto != AFMT_SONUS || srcsize < 0) return(false, 0);
	if (fmt == AFMT_CD) size = 4;
	else if (fmt == AFMT_S24LE_96K) size = 6;
	else if (fmt == AFMT_S32LE_48K) size = 8;
	else if (fmt == AFMT_S24LE_48K) size = 6;
	else return(false, 0);

	if (srcsize % size != 0) return(false, 0);
	frames = srcsize / size;

	if (fmt == AFMT_CD) {
		if (frames > 200000000) return(false, 0);	/* would overflow */
		/* frames * 160 / 147, rounded down */
		count = frames / 147 * 160 + frames % 147 * 160 / 147;
	} else if (fmt == AFMT_S32LE_48K || fmt == AFMT_S24LE_48K) count = frames;
	else count = frames / 2;

	/* 8 bytes per output frame */
	if (dst == null) return(true, count * 8);
	if (dstsize < count * 8) return(false, 0);
	if (src == null && count != 0) return(false, 0);

	aconv_init(&s, fmt, fmtto);
	ok, used, out = aconv_push(&s, src, srcsize, dst, count * 8);
	if (!ok) return(false, 0);
	ok, tail = aconv_flush(&s, dst + out, count * 8 - out);
	if (!ok) return(false, 0);

	return(true, out + tail);
}
