#include <stdio.h>
#include <libsonus/flac.h>
#include <libsonus/sonus.h>

/* FLAC or WAV (detected) -> WAV in the playback format: 48000 Hz, 32 bit, stereo.
 * WAV samples are little endian, unlike the words sonus() takes */

global struct flactowav flac;
global struct wavtoraw wav;
global struct aconv conv;
global byte inbuf[4096];
global byte wavbuf[4096];
global byte rawbuf[4096];
global word pcm[2048];
global byte outbuf[8192];
global byte header[44];
global word total;	/* bytes of samples written */
global FILE *out;
global bool isflac;

void fail (byte *why) {
	puts(why);
	exit(1);
}

/* redrawn in place, only when the percentage changes */
void progress (word done, word all) {
	global word last;
	word pct, i;

	pct = (word)((dword)done * (dword)100 / (dword)all);
	if (pct + 1 == last) return;
	last = pct + 1;		/* 0 means nothing drawn yet */

	fprintf(stderr, "\rconverting [");
	for (i = 0; i < 30; i++) fputc(i < pct * 30 / 100 ? '#' : '-', stderr);
	fprintf(stderr, "] %3d%%", pct);
}

void write_header (word size) {
	wav_put32(header, WAV_ID_RIFF);
	wav_put32(header + 4, size + 36);
	wav_put32(header + 8, WAV_ID_WAVE);
	wav_put32(header + 12, WAV_ID_FMT);
	wav_put32(header + 16, 16);
	wav_put16(header + 20, 1);	/* PCM */
	wav_put16(header + 22, SONUS_CHANNELS);
	wav_put32(header + 24, SONUS_RATE);
	wav_put32(header + 28, SONUS_RATE * 8);
	wav_put16(header + 32, 8);
	wav_put16(header + 34, 32);
	wav_put32(header + 36, WAV_ID_DATA);
	wav_put32(header + 40, size);

	if (fwrite(header, (size_t)1, (size_t)44, out) != (size_t)44) fail("write failed");
}

/* write the first size bytes of pcm */
void emit (word size) {
	word i;

	if (size > 0x7FFFFFFF - 44 - total) fail("file too long");
	for (i = 0; i < size / 4; i++) wav_put32(outbuf + i * 4, pcm[i]);
	if (fwrite(outbuf, (size_t)1, (size_t)size, out) != (size_t)size) fail("write failed");
	total += size;
}

/* WAV bytes -> samples -> 48000 Hz */
void convert (byte *src, word size) {
	word off, used, got, coff, cused, cgot;
	bool ok;

	off = 0;
	do {
		ok, used, got = wavtoraw_push(&wav, src + off, size - off, rawbuf, 4096);
		if (!ok) fail("bad WAV stream");
		off += used;

		if (got && conv.fmt == 0) aconv_init(&conv, wav.fmt, AFMT_SONUS);

		coff = 0;
		cgot = 0;
		while (got && (coff < got || cgot > 0)) {
			ok, cused, cgot = aconv_push(&conv, rawbuf + coff, got - coff, (byte *)pcm, 8192);
			if (!ok) fail("cannot convert");
			coff += cused;
			emit(cgot);
		}
	} while (off < size);
}

word main (word argc, byte **argv) {
	FILE *in;
	word n, off, used, got, length;
	bool ok;

	if (argc != 3) fail("usage: flac-to-sonus in.flac|in.wav out.wav");
	in = fopen(argv[1], "rb");
	if (in == null) fail("cannot open input");
	out = fopen(argv[2], "wb");
	if (out == null) fail("cannot open output");

	flactowav_init(&flac);
	wavtoraw_init(&wav);

	/* pick the decoder by the magic number, then start over */
	n = (word)fread(inbuf, (size_t)1, (size_t)4, in);
	if (n != 4) fail("input too short");
	if (wav_get32(inbuf) == 0x43614C66) isflac = true;	/* "fLaC" */
	else if (wav_get32(inbuf) == WAV_ID_RIFF) isflac = false;
	else fail("not a FLAC or WAV file");
	rewind(in);

	write_header(0);	/* rewritten once the size is known */
	length = 0;		/* in samples, if the FLAC says */

	for (;;) {
		n = (word)fread(inbuf, (size_t)1, (size_t)4096, in);
		if (!isflac) {
			if (n == 0) break;
			convert(inbuf, n);
			continue;
		}
		off = 0;
		do {
			ok, used, got = flactowav_push(&flac, inbuf + off, n - off, wavbuf, 4096);
			if (!ok) fail("bad FLAC stream");
			off += used;
			if (got) convert(wavbuf, got);

			/* left counts down as frames are decoded */
			if (length == 0 && flac.left > 0) length = flac.left;
			if (length > 0) progress(length - flac.left, length);
		} while (off < n || got > 0);

		if (n == 0) break;
	}
	fclose(in);

	if (isflac) {
		ok, _ = flactowav_flush(&flac, null, 0);
		if (!ok) fail("truncated FLAC");
	}
	ok, _ = wavtoraw_flush(&wav, null, 0);
	if (!ok) fail("truncated WAV");
	ok, got = aconv_flush(&conv, (byte *)pcm, 8192);
	if (!ok) fail("cannot convert");
	emit(got);

	rewind(out);
	write_header(total);
	fclose(out);

	if (length > 0) fputc('\n', stderr);
	else puts("done");
	return(0);
}
