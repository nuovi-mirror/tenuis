#include <libt/memory.h>
#include <libt/numbers.h>
#include <libt/stdio.h>
#include <stdarg.h>
#include <stdint.h>

/*
 * %[flags][width][.precision][length]conversion
 *   flags:       - + space # 0
 *   width, prec: digits or *
 *   length:      hh h l ll j z t L
 *   conversion:  d i u o x X c s p n f F e E g G %
 * Not supported: %a, %ls, %lc, positional arguments.
 */

#define __FMT_LEFT 1
#define __FMT_PLUS 2
#define __FMT_SPACE 4
#define __FMT_ALT 8
#define __FMT_ZERO 16

#define __FMT_CHUNK 256
#define __FMT_DIGITS 1500	/* an exact double needs at most ~1400 */
#define __FMT_LIMBS 36

/* where the output goes: a string (kind 0), a VM stream (1) or a FILE (2) */
struct __fmtout {
	int kind;
	byte *dst;
	word size;		/* room in dst, including the NUL */
	word stream;
	FILE *file;
	word total;		/* length of the complete output */
	word used;		/* bytes waiting in chunk */
	bool failed;
	byte chunk[__FMT_CHUNK];
};

struct __fmtspec {
	int flags;
	word width;
	word prec;		/* -1 when not given */
};

void __fmtflush (struct __fmtout *o) {
	if (o->used == 0) return;
	if (o->kind == 1) {
		if (iowrite(o->stream, o->chunk, o->used) != true) o->failed = true;
	} else if (o->kind == 2) {
		if (fwrite(o->chunk, 1, o->used, o->file) != o->used) o->failed = true;
	}
	o->used = 0;
}

void __fmtputc (struct __fmtout *o, byte c) {
	if (o->kind == 0) {
		if (o->total < o->size - 1 && o->size > 0) o->dst[o->total] = c;
	} else {
		o->chunk[o->used] = c;
		o->used++;
		if (o->used == __FMT_CHUNK) __fmtflush(o);
	}
	o->total++;
}

void __fmtrep (struct __fmtout *o, byte c, word n) {
	while (n > 0) { __fmtputc(o, c); n--; }
}

void __fmtmem (struct __fmtout *o, const byte *s, word n) {
	word i;

	for (i = 0; i < n; i++) __fmtputc(o, s[i]);
}

/* everything left of the body: padding and the sign or base prefix */
void __fmtopen (struct __fmtout *o, struct __fmtspec *f, const byte *pre, word npre, word body) {
	word pad = f->width - npre - body;

	if (!(f->flags & (__FMT_LEFT | __FMT_ZERO))) __fmtrep(o, ' ', pad);
	__fmtmem(o, pre, npre);
	if ((f->flags & (__FMT_LEFT | __FMT_ZERO)) == __FMT_ZERO) __fmtrep(o, '0', pad);
}

void __fmtclose (struct __fmtout *o, struct __fmtspec *f, word npre, word body) {
	if (f->flags & __FMT_LEFT) __fmtrep(o, ' ', f->width - npre - body);
}

void __fmtint (struct __fmtout *o, struct __fmtspec *f, unsigned dword v, bool neg, bool sgn, word base, bool upper) {
	const byte *set = upper ? "0123456789ABCDEF" : "0123456789abcdef";
	byte rev[24];
	byte pre[2];
	word n = 0, npre = 0, zeros = 0, i;
	bool nonzero = v != (unsigned dword)0;

	while (v != (unsigned dword)0) {
		rev[n++] = set[(word)(v % (unsigned dword)base)];
		v = v / (unsigned dword)base;
	}

	if (f->prec < 0) {
		if (n == 0) rev[n++] = '0';
	} else {
		f->flags = f->flags & ~__FMT_ZERO;
		if (f->prec > n) zeros = f->prec - n;
	}

	if (neg) pre[npre++] = '-';
	else if (sgn && (f->flags & __FMT_PLUS)) pre[npre++] = '+';
	else if (sgn && (f->flags & __FMT_SPACE)) pre[npre++] = ' ';

	if (f->flags & __FMT_ALT) {
		if (base == 16 && nonzero) { pre[npre++] = '0'; pre[npre++] = upper ? 'X' : 'x'; }
		if (base == 8 && zeros == 0 && (n == 0 || rev[n - 1] != '0')) zeros = 1;
	}

	__fmtopen(o, f, pre, npre, zeros + n);
	__fmtrep(o, '0', zeros);
	for (i = n - 1; i >= 0; i--) __fmtputc(o, rev[i]);
	__fmtclose(o, f, npre, zeros + n);
}

/* The exact decimal value of a finite, non-negative double: 0.d[0]d[1]...d[n-1] * 10^*pt */
word __fmtexact (unsigned dword bits, byte *d, word *pt) {
	unsigned word a[__FMT_LIMBS];
	unsigned word chunks[40];
	unsigned dword m, ip, c;
	word be, e, k, nl, n, nc, i, j, lead;
	unsigned word x;

	be = (word)((bits >> 52) & (unsigned dword)0x7ff);
	m = bits & (((unsigned dword)1 << 52) - (unsigned dword)1);
	if (be != 0) { m = m | ((unsigned dword)1 << 52); e = be - 1075; }
	else e = -1074;

	n = 0;
	for (i = 0; i < __FMT_LIMBS; i++) a[i] = 0;

	/* the integer part, nine digits at a time */
	ip = 0;
	if (e >= 0) ip = m;
	else if (e > -64) ip = m >> (-e);
	a[0] = (unsigned word)ip;
	a[1] = (unsigned word)(ip >> 32);
	if (e > 0) __ubshl(a, e, __FMT_LIMBS);

	nc = 0;
	for (;;) {
		bool any = false;

		c = 0;
		for (i = __FMT_LIMBS - 1; i >= 0; i--) {
			c = (c << 32) | (unsigned dword)a[i];
			a[i] = (unsigned word)(c / (unsigned dword)1000000000);
			c = c % (unsigned dword)1000000000;
			if (a[i] != 0) any = true;
		}
		chunks[nc++] = (unsigned word)c;
		if (!any) break;
	}

	for (j = nc - 1; j >= 0; j--) {
		byte g[9];

		x = chunks[j];
		for (i = 8; i >= 0; i--) { g[i] = (byte)(x % 10); x = x / 10; }
		for (i = 0; i < 9; i++)
			if (n > 0 || g[i] != 0) d[n++] = g[i];
	}
	*pt = n;

	/* the fraction: a / 2^k, one decimal digit per multiplication by ten */
	if (e >= 0) return(n);
	k = -e;
	ip = m;
	if (k < 64) ip = m & (((unsigned dword)1 << k) - (unsigned dword)1);
	nl = k / 32 + 2;
	for (i = 0; i < __FMT_LIMBS; i++) a[i] = 0;
	a[0] = (unsigned word)ip;
	a[1] = (unsigned word)(ip >> 32);

	for (;;) {
		bool any = false;
		word q = k / 32, r = k % 32;

		for (i = 0; i < nl; i++) if (a[i] != 0) any = true;
		if (!any) break;

		__ubmul1(a, a, 10, nl);
		x = a[q] >> r;
		if (r != 0) x = x | (a[q + 1] << (32 - r));
		a[q] = a[q] & (((unsigned word)1 << r) - (unsigned word)1);
		a[q + 1] = 0;

		lead = (word)x;
		if (n == 0 && lead == 0) *pt = *pt - 1;
		else d[n++] = (byte)lead;
	}

	return(n);
}

/* keep the first m digits, rounding to nearest, ties to even */
word __fmtround (byte *d, word n, word *pt, word m) {
	word i;
	bool up = false;

	if (m >= n) return(n);
	if (m < 0) return(0);

	if (d[m] > 5) up = true;
	else if (d[m] == 5) {
		for (i = m + 1; i < n; i++) if (d[i] != 0) up = true;
		if (!up && m > 0 && (d[m - 1] & 1)) up = true;
	}

	if (!up) return(m);
	for (i = m - 1; i >= 0; i--) {
		if (d[i] < 9) { d[i] = d[i] + 1; return(i + 1); }
	}
	d[0] = 1;
	*pt = *pt + 1;
	return(1);
}

byte __fmtdigit (const byte *d, word n, word i) {
	if (i < 0 || i >= n) return('0');
	return((byte)('0' + d[i]));
}

void __fmtfloat (struct __fmtout *o, struct __fmtspec *f, double v, byte conv) {
	unsigned dword bits = *(unsigned dword *)&v;
	bool upper = conv == 'F' || conv == 'E' || conv == 'G';
	bool general = conv == 'g' || conv == 'G';
	bool sci = conv == 'e' || conv == 'E';
	byte d[__FMT_DIGITS];
	byte pre[1];
	byte ex[8];
	word npre = 0, n, pt, prec, x, ax, body, nint, nex, i;
	bool dot;

	if ((bits >> 63) != (unsigned dword)0) pre[npre++] = '-';
	else if (f->flags & __FMT_PLUS) pre[npre++] = '+';
	else if (f->flags & __FMT_SPACE) pre[npre++] = ' ';
	bits = bits & (((unsigned dword)1 << 63) - (unsigned dword)1);

	if ((bits >> 52) == (unsigned dword)0x7ff) {
		const byte *s;

		if ((bits << 12) != (unsigned dword)0) s = upper ? "NAN" : "nan";
		else s = upper ? "INF" : "inf";
		f->flags = f->flags & ~__FMT_ZERO;
		__fmtopen(o, f, pre, npre, 3);
		__fmtmem(o, s, 3);
		__fmtclose(o, f, npre, 3);
		return;
	}

	n = 0;
	pt = 1;
	if (bits != (unsigned dword)0) n = __fmtexact(bits, d, &pt);

	prec = f->prec < 0 ? 6 : f->prec;

	if (general) {
		if (prec == 0) prec = 1;
		n = __fmtround(d, n, &pt, prec);
		x = n == 0 ? 0 : pt - 1;
		sci = x < -4 || x >= prec;
		prec = sci ? prec - 1 : prec - 1 - x;
		if (!(f->flags & __FMT_ALT)) {
			word have;

			while (n > 0 && d[n - 1] == 0) n--;
			have = sci ? n - 1 : n - pt;
			if (have < 0) have = 0;
			if (prec > have) prec = have;
		}
	} else if (sci) {
		n = __fmtround(d, n, &pt, prec + 1);
	} else {
		n = __fmtround(d, n, &pt, pt + prec);
	}

	dot = prec > 0 || (f->flags & __FMT_ALT) != 0;

	nex = 0;
	if (sci) {
		byte rev[4];
		word nr = 0;

		x = n == 0 ? 0 : pt - 1;
		ax = x < 0 ? -x : x;
		ex[nex++] = upper ? 'E' : 'e';
		ex[nex++] = x < 0 ? '-' : '+';
		do { rev[nr++] = (byte)('0' + ax % 10); ax = ax / 10; } while (ax > 0);
		if (nr < 2) rev[nr++] = '0';
		while (nr > 0) ex[nex++] = rev[--nr];
		nint = 1;
	} else {
		nint = (n > 0 && pt > 0) ? pt : 1;
	}

	body = nint + (dot ? 1 : 0) + prec + nex;
	__fmtopen(o, f, pre, npre, body);

	if (sci) __fmtputc(o, __fmtdigit(d, n, 0));
	else if (n > 0 && pt > 0) for (i = 0; i < pt; i++) __fmtputc(o, __fmtdigit(d, n, i));
	else __fmtputc(o, '0');

	if (dot) __fmtputc(o, '.');
	for (i = 0; i < prec; i++) __fmtputc(o, __fmtdigit(d, n, (sci ? 1 : pt) + i));
	__fmtmem(o, ex, nex);

	__fmtclose(o, f, npre, body);
}

word __fmtnum (const byte **p) {
	word v = 0;

	while (**p >= '0' && **p <= '9') {
		v = v * 10 + (**p - '0');
		(*p)++;
	}
	return(v);
}

void __fmtrun (struct __fmtout *o, const byte *p, va_list *args) {
	struct __fmtspec f;

	while (*p) {
		const byte *start;
		int len = 0;		/* -2 hh, -1 h, 1 l/z/t, 2 ll/j */
		byte c;

		if (*p != '%') { __fmtputc(o, *p); p++; continue; }
		start = p;
		p++;

		f.flags = 0;
		f.prec = -1;
		for (;;) {
			if (*p == '-') f.flags = f.flags | __FMT_LEFT;
			else if (*p == '+') f.flags = f.flags | __FMT_PLUS;
			else if (*p == ' ') f.flags = f.flags | __FMT_SPACE;
			else if (*p == '#') f.flags = f.flags | __FMT_ALT;
			else if (*p == '0') f.flags = f.flags | __FMT_ZERO;
			else break;
			p++;
		}

		if (*p == '*') {
			f.width = va_arg(*args, int);
			if (f.width < 0) { f.flags = f.flags | __FMT_LEFT; f.width = -f.width; }
			p++;
		} else f.width = __fmtnum(&p);

		if (*p == '.') {
			p++;
			if (*p == '*') {
				f.prec = va_arg(*args, int);
				if (f.prec < 0) f.prec = -1;
				p++;
			} else f.prec = __fmtnum(&p);
		}

		if (*p == 'h') { len = -1; p++; if (*p == 'h') { len = -2; p++; } }
		else if (*p == 'l') { len = 1; p++; if (*p == 'l') { len = 2; p++; } }
		else if (*p == 'j') { len = 2; p++; }
		else if (*p == 'z' || *p == 't') { len = 1; p++; }
		else if (*p == 'L') p++;

		c = *p;
		if (c) p++;

		if (c == 'd' || c == 'i') {
			unsigned dword u;
			bool neg;

			if (len == 2) {
				long long v = va_arg(*args, long long);

				neg = v < 0;
				u = (unsigned dword)v;
				if (neg) u = (unsigned dword)0 - u;
			} else {
				int w = va_arg(*args, int);

				if (len == -1) { w = w & 0xFFFF; if (w & 0x8000) w = w - 0x10000; }
				if (len == -2) { w = w & 0xFF; if (w & 0x80) w = w - 0x100; }
				/* widening a word zero extends, so take the magnitude first */
				neg = w < 0;
				u = neg ? (unsigned word)0 - (unsigned word)w : (unsigned word)w;
			}
			__fmtint(o, &f, u, neg, true, 10, false);
		} else if (c == 'u' || c == 'o' || c == 'x' || c == 'X') {
			unsigned dword u;

			if (len == 2) u = va_arg(*args, unsigned long long);
			else {
				unsigned word w = va_arg(*args, unsigned int);

				if (len == -1) w = w & 0xFFFF;
				if (len == -2) w = w & 0xFF;
				u = w;
			}
			__fmtint(o, &f, u, false, false, c == 'u' ? 10 : (c == 'o' ? 8 : 16), c == 'X');
		} else if (c == 'p') {
			unsigned word w = (unsigned word)va_arg(*args, void *);

			f.flags = f.flags | __FMT_ALT;
			__fmtint(o, &f, w, false, false, 16, false);
		} else if (c == 'c') {
			byte ch = (byte)va_arg(*args, int);

			f.flags = f.flags & ~__FMT_ZERO;
			__fmtopen(o, &f, "", 0, 1);
			__fmtputc(o, ch);
			__fmtclose(o, &f, 0, 1);
		} else if (c == 's') {
			const byte *s = va_arg(*args, const byte *);
			word n = 0;

			if (s == null) s = "(null)";
			/* with a precision, s need not be terminated */
			while ((f.prec < 0 || n < f.prec) && s[n]) n++;
			f.flags = f.flags & ~__FMT_ZERO;
			__fmtopen(o, &f, "", 0, n);
			__fmtmem(o, s, n);
			__fmtclose(o, &f, 0, n);
		} else if (c == 'f' || c == 'F' || c == 'e' || c == 'E' || c == 'g' || c == 'G') {
			double v = va_arg(*args, double);

			__fmtfloat(o, &f, v, c);
		} else if (c == 'n') {
			int *where = va_arg(*args, int *);

			*where = o->total;
		} else if (c == '%') {
			__fmtputc(o, '%');
		} else {
			/* unknown: show it as written */
			__fmtmem(o, start, (word)p - (word)start);
		}
	}
}

/* b: write to the VM stream. Otherwise write to out, which holds buffsize bytes.
   Returns the bytes written and the length of the complete output */
word, word fmtvprint(bool b, word stream, byte *out, word buffsize, const byte *fmt, va_list *args) {
	struct __fmtout o;

	if (fmt == null) return(0, 0);

	o.kind = b ? 1 : 0;
	o.stream = stream;
	o.dst = out;
	o.size = out == null ? 0 : buffsize;
	o.total = 0;
	o.used = 0;
	o.failed = false;

	__fmtrun(&o, fmt, args);

	if (b) {
		__fmtflush(&o);
		if (o.failed) return(0, o.total);
		return(o.total, o.total);
	}
	if (o.size == 0) return(0, o.total);
	if (o.total < o.size - 1) { out[o.total] = '\0'; return(o.total, o.total); }
	out[o.size - 1] = '\0';
	return(o.size - 1, o.total);
}

word, word fmtprint(bool b, word stream, byte *out, word buffsize, const byte *fmt, ...) {
	va_list args;
	va_start(args, fmt);

	word written, required;
	written, required = fmtvprint(b, stream, out, buffsize, fmt, &args);

	va_end(args);
	return(written, required);
}
