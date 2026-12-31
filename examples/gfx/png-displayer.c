/* pngview file.png: 8-bit, non-interlaced, up to 4096x2160, scaled to fit the
 * window */
#include <libgfx/fb.h>
#include <libsors/reducere.h>
#include <libt/error.h>
#include <libt/memory.h>
#include <libt/stdio.h>
#include <libt/string.h>
#include <libt/vfs.h>

/* the largest image */
#define MAXW 4096
#define MAXH 2160
/* the largest window the machine will report */
#define MAXSW GFX_FBMAXW
#define MAXSH GFX_FBMAXH
#define MAXFILE (16 * 1024 * 1024)
#define PATHMAX 1024

struct png { word w, h, type, bpp, zlen; };

global byte file[MAXFILE];
global byte zdata[MAXFILE];
global byte raw[MAXH * (MAXW * 4 + 1)];
global byte pal[768];
global byte path[PATHMAX + 8];
global word image[MAXW * MAXH];
global word screen[MAXSW * MAXSH];
global word column[MAXSW];	/* the image column for each window column */

/* absolute paths go to %real, relative ones to %curr */
bool _mkpath (const byte *name, byte *out) {
	if (lenofstr(name) > PATHMAX) return(false);
	if (name[0] == '/') copystr((const byte *)"%real", out);
	else copystr((const byte *)"%curr/", out);
	appendstr(out, name);
	return(true);
}

/* returns the file size; a file which fills the buffer is too large */
bool, word _load (const byte *name) {
	bool ok;
	word fd, n;
	word size = 0;

	ok, fd = vfsopen(name, VFSFLAGS_R);
	if (!ok) return(false, fd);
	while (size < MAXFILE) {
		ok, n = vfsread(fd, &file[size], (dword)(MAXFILE - size), (dword)size);
		if (!ok) return(false, n);
		if (n == 0) break;
		size += n;
	}

	_, _ = vfsclose(fd);
	if (size == MAXFILE) return(false, terrcode_generic);
	return(true, size);
}

word _iabs (word v) { return(v < 0 ? -v : v); }
word _be32 (const byte *p) { return(((word)p[0] << 24) | ((word)p[1] << 16) | ((word)p[2] << 8) | (word)p[3]); }

bool _parse (struct png *p, word size) {
	word pos = 8;

	if (size < 33 || _be32(file) != 0x89504E47) return(false);
	p->w = 0; p->h = 0; p->zlen = 0;
	while (pos + 12 <= size) {
		word len = _be32(&file[pos]);
		word tag = _be32(&file[pos + 4]);
		byte *d = &file[pos + 8];

		if (len < 0 || len > size - pos - 12) return(false);
		if (tag == 0x49484452) { /* IHDR */
			if (len != 13 || d[8] != 8 || d[12] != 0) return(false);
			p->w = _be32(d);
			p->h = _be32(d + 4);
			p->type = (word)d[9];
		} else if (tag == 0x504C5445) /* PLTE */ for (word i = 0; i < len && i < 768; i++) pal[i] = d[i];
		else if (tag == 0x49444154) /* IDAT */ for (word i = 0; i < len; i++) zdata[p->zlen++] = d[i];
		pos += len + 12;
	}

	if (p->w <= 0 || p->h <= 0 || p->w > MAXW || p->h > MAXH) return(false);
	if (p->type == 0 || p->type == 3) p->bpp = 1;
	else if (p->type == 2) p->bpp = 3;
	else if (p->type == 4) p->bpp = 2;
	else if (p->type == 6) p->bpp = 4;
	else return(false);
	return(p->zlen > 2);
}

word _paeth (word a, word b, word c) {
	word p = a + b - c;
	word pa = _iabs(p - a), pb = _iabs(p - b), pc = _iabs(p - c);

	if (pa <= pb && pa <= pc) return(a);
	return(pb <= pc ? b : c);
}

void _unfilter (const struct png *p) {
	word stride = p->w * p->bpp;
	word bpp = p->bpp;

	for (word y = 0; y < p->h; y++) {
		byte *row = &raw[y * (stride + 1) + 1];
		byte *up = row - stride - 1;
		word filter = (word)row[-1];

		for (word x = 0; x < stride; x++) {
			word a = x >= bpp ? (word)row[x - bpp] : 0;
			word b = y ? (word)up[x] : 0;
			word c = (y && x >= bpp) ? (word)up[x - bpp] : 0;
			word add = 0;

			if (filter == 1) add = a;
			else if (filter == 2) add = b;
			else if (filter == 3) add = (a + b) / 2;
			else if (filter == 4) add = _paeth(a, b, c);
			row[x] = (byte)(((word)row[x] + add) & 255);
		}
	}
}

/* to XRGB8888, blending any alpha over black */
void _convert (const struct png *p) {
	word stride = p->w * p->bpp;

	for (word y = 0; y < p->h; y++)
		for (word x = 0; x < p->w; x++) {
			byte *s = &raw[y * (stride + 1) + 1 + x * p->bpp];
			word r, g, b;
			word a = 255;

			if (p->type == 2 || p->type == 6) {
				r = (word)s[0]; g = (word)s[1]; b = (word)s[2];
				if (p->type == 6) a = (word)s[3];
			} else if (p->type == 3) {
				word i = (word)s[0] * 3;
				r = (word)pal[i]; g = (word)pal[i + 1]; b = (word)pal[i + 2];
			} else {
				r = (word)s[0]; g = r; b = r;
				if (p->type == 4) a = (word)s[1];
			}

			r = r * a / 255; g = g * a / 255; b = b * a / 255;
			image[y * p->w + x] = (r << 16) | (g << 8) | b;
		}
}

/* draw the image as large as the window allows, keeping its shape, centred on
 * black. nearest neighbour sampling */
void _scale (const struct png *p, word sw, word sh) {
	word dw = sw;
	word dh = p->h * sw / p->w;

	if (dh > sh) {
		dh = sh;
		dw = p->w * sh / p->h;
	}
	if (dw < 1) dw = 1;
	if (dh < 1) dh = 1;

	word left = (sw - dw) / 2;
	word top = (sh - dh) / 2;

	for (word x = 0; x < dw; x++) column[x] = x * p->w / dw;

	_ = setmem(screen, 0, sw * sh);

	word last = -1;
	for (word y = 0; y < dh; y++) {
		word sy = y * p->h / dh;
		word *out = &screen[(top + y) * sw + left];

		if (sy == last) {
			/* enlarging repeats rows: copy the one above */
			_ = copymem(out - sw, out, dw);
		} else {
			const word *in = &image[sy * p->w];
			for (word x = 0; x < dw; x++) out[x] = in[column[x]];
			last = sy;
		}
	}
}

word main (word argc, byte **argv) {
	bool ok;
	word size, err, outlen;
	struct png p;
	struct fbinfo info;

	declare(argc == 2, "usage: [tenuis] [program] file.png");
	declare(_mkpath((const byte *)argv[1], path), "path is too long");

	ok, size = _load(path);
	declare(ok, "cannot read file, or it is too large");
	declare(_parse(&p, size), "unsupported or damaged PNG");

	/* a zlib stream, decoded by the host, which checks its Adler-32 */
	{
		inflatestream s;
		word h = inflateopen(INFLATE_ZLIB);

		declare(h >= 0, "cannot open a decompressor");
		s.nextin = zdata;
		s.availin = p.zlen;
		s.nextout = raw;
		s.availout = (word)sizeof(raw);
		err = inflatepush(h, &s);
		_ = inflateclose(h);
		outlen = (word)sizeof(raw) - s.availout;
	}
	declare(err == REDUCERE_END, "decompression failed");
	declare(outlen == p.h * (p.w * p.bpp + 1), "wrong data length");

	_unfilter(&p);
	_convert(&p);

	word sw = 0, sh = 0;	/* the window size the screen was drawn for */
	for (;;) {
		if (!fbquery(&info)) return(true);

		if (info.width != sw || info.height != sh) {
			declare(info.width <= MAXSW && info.height <= MAXSH, "window too large");
			sw = info.width;
			sh = info.height;
			_scale(&p, sw, sh);
		}

		if (!fbwrite(screen)) return(true);
	}
}
