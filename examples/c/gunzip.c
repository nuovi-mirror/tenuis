#include <libsors/reducere.h>
#include <libt/vfs.h>
#include <libt/string.h>
#include <libt/stdio.h>

/* small gunzip-like demo */

#define BUFSIZE 4096
#define PATHMAX 1024

gzstream gz;	/* file scope: it holds a 32K window */
byte inbuf[BUFSIZE];
byte outbuf[BUFSIZE];
byte inpath[PATHMAX + 8];
byte outpath[PATHMAX + 8];

/* absolute paths go to %real, relative ones to %curr */
bool mkpath (const byte *path, byte *out) {
	if (lenofstr(path) > PATHMAX) return false;
	if (path[0] == '/') copystr("%real", out);
	else copystr("%curr/", out);
	appendstr(out, path);
	return true;
}

bool writeall (word fd, byte *buf, word len, dword offset) {
	bool ok;
	word n;
	word done = 0;

	while (done < len) {
		ok, n = vfswrite(fd, buf + done, len - done, offset + done);
		if (!ok || n == 0) return false;
		done += n;
	}
	return true;
}

/* decompress all of in; writes to out only if dowrite is set */
bool unpack (word in, word out, bool dowrite) {
	bool ok;
	word n, have;
	word r = REDUCERE_OK;
	dword inoff = 0;
	dword outoff = 0;

	gzinit(&gz);
	while (true) {
		ok, n = vfsread(in, &inbuf[0], BUFSIZE, inoff);
		if (!ok) {
			sprint("read error");
			return false;
		}
		if (n == 0) break;
		inoff += n;
		gz.nextin = &inbuf[0];
		gz.availin = n;

		do {
			if (r == REDUCERE_END) gzinit(&gz);	/* next member */
			gz.nextout = &outbuf[0];
			gz.availout = BUFSIZE;
			r = gzpush(&gz);
			if (r < 0) {
				sprint("bad or corrupt gzip data");
				return false;
			}
			have = BUFSIZE - gz.availout;
			if (dowrite && !writeall(out, &outbuf[0], have, outoff)) {
				sprint("write error");
				return false;
			}
			outoff += have;
		} while (gz.availin > 0 || (r == REDUCERE_OK && gz.availout == 0));
	}

	if (r != REDUCERE_END) {
		sprint("truncated input");
		return false;
	}
	return true;
}

int main (int argc, char **argv) {
	bool ok, good;
	word in, out, old, st;

	if (argc != 3) {
		sprint("usage: vm gunzip.bin in.gz out");
		return 2;
	}
	if (!mkpath((byte *)argv[1], &inpath[0]) || !mkpath((byte *)argv[2], &outpath[0])) {
		sprint("path too long");
		return 1;
	}

	ok, in = vfsopen(&inpath[0], VFSFLAGS_R);
	if (!ok) {
		sprint("cannot open input");
		return 1;
	}

	/* first pass only checks, so bad input leaves an existing output alone */
	if (!unpack(in, 0, false)) return 1;

	/* there is no truncate flag, so remove any old output first */
	ok, old = vfsopen(&outpath[0], VFSFLAGS_DEL);
	if (ok) ok, st = vfsclose(old);

	ok, out = vfsopen(&outpath[0], VFSFLAGS_W | VFSFLAGS_CREAT);
	if (!ok) {
		sprint("cannot create output");
		return 1;
	}

	good = unpack(in, out, true);
	ok, st = vfsclose(out);
	ok, st = vfsclose(in);
	if (!good) return 1;
	return 0;
}
