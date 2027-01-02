#include <stdio.h>
#include <libsonus/flac.h>
#include <libsonus/sonus.h>

/* decode all of a short FLAC file, then play it */

#define MAXWORDS 1440000	/* 15 s of stereo at 48000 Hz */

global struct flactowav flac;
global struct wavtoraw wav;
global struct aconv conv;
global byte inbuf[4096];
global byte wavbuf[4096];
global byte rawbuf[4096];
global word pcm[MAXWORDS];
global word npcm;

void fail (byte *why) {
	puts(why);
	exit(1);
}

/* WAV bytes -> samples -> 48000 Hz words, appended to pcm */
void convert (byte *src, word size) {
	word off, used, got, coff, cused, cgot;
	bool ok;

	off = 0;
	do {
		ok, used, got = wavtoraw_push(&wav, src + off, size - off, rawbuf, 4096);
		if (!ok) fail("bad WAV stream");
		off += used;

		/* the format is known once samples come out */
		if (got && conv.fmt == 0) aconv_init(&conv, wav.fmt, AFMT_SONUS);

		coff = 0;
		cgot = 0;
		while (got && (coff < got || cgot > 0)) {
			ok, cused, cgot = aconv_push(&conv, rawbuf + coff, got - coff,
				(byte *)(pcm + npcm), (MAXWORDS - npcm) * 4);
			if (!ok) fail("cannot convert");
			coff += cused;
			npcm += cgot / 4;
			if (coff < got && cused == 0 && cgot == 0) fail("file too long");
		}
	} while (off < size);
}

word main (word argc, byte **argv) {
	byte *path;
	FILE *in;
	word n, off, used, got, ms;
	bool ok;

	path = argc > 1 ? argv[1] : "examples/assets/demo-audio.flac";
	in = fopen(path, "rb");
	if (in == null) fail("cannot open input");

	flactowav_init(&flac);
	wavtoraw_init(&wav);

	puts("decoding...");
	for (;;) {
		n = (word)fread(inbuf, (size_t)1, (size_t)4096, in);
		off = 0;
		do {
			ok, used, got = flactowav_push(&flac, inbuf + off, n - off, wavbuf, 4096);
			if (!ok) fail("bad FLAC stream");
			off += used;
			if (got) convert(wavbuf, got);
		} while (off < n || got > 0);

		if (n == 0) break;
	}
	fclose(in);

	ok, _ = flactowav_flush(&flac, null, 0);
	if (!ok) fail("truncated FLAC");
	ok, _ = wavtoraw_flush(&wav, null, 0);
	if (!ok) fail("truncated WAV");
	ok, got = aconv_flush(&conv, (byte *)(pcm + npcm), (MAXWORDS - npcm) * 4);
	if (!ok) fail("cannot convert");
	npcm += got / 4;

	puts("playing...");
	ok, ms = sonus(pcm, npcm);
	if (!ok) fail("playback failed (is Tenuis built with AUDIO?)");

	printf("played %d ms\n", ms);
	return(0);
}
