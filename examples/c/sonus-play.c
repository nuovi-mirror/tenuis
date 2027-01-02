#include <stdio.h>
#include <libsonus/wav.h>
#include <libsonus/sonus.h>

/* play a WAV made by flac-to-sonus, reading as it goes */

global byte header[44];
global byte inbuf[32768];
global word pcm[8192];

void fail (byte *why) {
	puts(why);
	exit(1);
}

#define BYTERATE (SONUS_RATE * 8)

/* a bar which fills as the time left runs out */
void progress (word left, word size) {
	word secs, fill, i;

	secs = left / BYTERATE + (left % BYTERATE ? 1 : 0);	/* round up */
	fill = size ? (word)((dword)(size - left) * (dword)30 / (dword)size) : 30;

	fprintf(stderr, "\rplaying [");
	for (i = 0; i < 30; i++) fputc(i < fill ? '#' : '-', stderr);
	fprintf(stderr, "] %d:%02d left ", secs / 60, secs % 60);
}

word main (word argc, byte **argv) {
	FILE *in;
	word size, left, want, n, i;
	bool ok;

	if (argc != 2) fail("usage: sonus-play in.wav");
	in = fopen(argv[1], "rb");
	if (in == null) fail("cannot open input");

	/* only the plain 44 byte header */
	if (fread(header, (size_t)1, (size_t)44, in) != (size_t)44
		|| wav_get32(header) != WAV_ID_RIFF || wav_get32(header + 8) != WAV_ID_WAVE
		|| wav_get32(header + 12) != WAV_ID_FMT || wav_get32(header + 16) != 16
		|| wav_get16(header + 20) != 1 || wav_get16(header + 22) != SONUS_CHANNELS
		|| wav_get32(header + 24) != SONUS_RATE || wav_get16(header + 34) != 32
		|| wav_get32(header + 36) != WAV_ID_DATA)
		fail("not a 48000 Hz 32 bit stereo WAV");

	left = wav_get32(header + 40);
	if (left < 0 || left % 8 != 0) fail("bad data size");

	size = left;
	while (left > 0) {
		progress(left, size);
		want = left < 32768 ? left : 32768;
		n = (word)fread(inbuf, (size_t)1, (size_t)want, in);
		if (n != want) fail("truncated");

		for (i = 0; i < n / 4; i++) pcm[i] = wav_get32(inbuf + i * 4);

		ok, _ = sonus_push(pcm, n / 4);
		if (!ok) fail("playback failed (is Tenuis built with AUDIO?)");
		left -= n;
	}

	ok, _ = sonus_drain();
	if (!ok) fail("playback failed");
	progress(0, size);
	fputc('\n', stderr);

	fclose(in);
	return(0);
}
