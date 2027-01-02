#include <stdio.h>
#include <libsonus/flac.h>

global struct flactowav flac;
global byte inbuf[4096];
global byte outbuf[4096];

/* flactowav in.flac out.wav */
word main (word argc, byte **argv) {
	FILE *in, *out;
	word n, off, used, got;
	bool ok;

	if (argc != 3) { puts("usage: flactowav in.flac out.wav"); return(1); }
	in = fopen(argv[1], "rb");
	if (in == null) return(1);
	out = fopen(argv[2], "wb");
	if (out == null) return(1);

	flactowav_init(&flac);
	for (;;) {
		n = (word)fread(inbuf, (size_t)1, (size_t)4096, in);
		off = 0;

		/* until the input is taken and nothing more comes out */
		do {
			ok, used, got = flactowav_push(&flac, inbuf + off, n - off, outbuf, 4096);
			if (!ok) { puts("flactowav: bad stream"); return(1); }
			fwrite(outbuf, (size_t)1, (size_t)got, out);
			off += used;
		} while (off < n || got > 0);

		if (n == 0) break;
	}

	ok, _ = flactowav_flush(&flac, null, 0);
	if (!ok) { puts("flactowav: truncated"); return(1); }
	fclose(in);
	fclose(out);
	return(0);
}
