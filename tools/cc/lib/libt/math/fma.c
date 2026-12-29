#include <libt/math.h>

/* fused multiply-add in integer arithmetic, rounding once, ties to even */

/* mantissa and exponent of a finite nonzero double: m * 2^e, bit 52 set */
unsigned dword, word __fmasplit (unsigned dword b) {
	word e = (word)((b >> 52) & (unsigned dword)0x7ff);
	unsigned dword m = b & (((unsigned dword)1 << 52) - 1);

	if (e == 0) {
		e = 1;
		while ((m >> 52) == 0) {
			m <<= 1;
			e--;
		}
	} else m |= (unsigned dword)1 << 52;
	return(m, e - 1075);
}

/* 128-bit shift right, ORing any lost bits into bit 0 */
unsigned dword, unsigned dword __shrjam (unsigned dword h, unsigned dword l, word n) {
	if (n == 0) return(h, l);
	if (n >= 128) return(0, (h | l) != 0 ? 1 : 0);

	unsigned dword lost;
	if (n >= 64) {
		lost = l;
		if (n > 64) lost |= h << (128 - n);
		l = h >> (n - 64);
		h = 0;
	} else {
		lost = l << (64 - n);
		l = (l >> n) | (h << (64 - n));
		h >>= n;
	}

	if (lost != 0) l |= 1;
	return(h, l);
}

double fpfma (double a, double b, double c) {
	/* a*b is finite or irrelevant here */
	if (c - c != 0.0 && a - a == 0.0 && b - b == 0.0) return(c);
	/* these are exact, or round only once */
	if (a - a != 0.0 || b - b != 0.0) return(a * b + c);
	if (a == 0.0 || b == 0.0) return(a * b + c);
	if (c == 0.0) return(a * b);

	unsigned dword ab = *(unsigned dword *)&a;
	unsigned dword bb = *(unsigned dword *)&b;
	unsigned dword cb = *(unsigned dword *)&c;

	unsigned dword ma, mb, mc;
	word ea, eb, ec;
	ma, ea = __fmasplit(ab);
	mb, eb = __fmasplit(bb);
	mc, ec = __fmasplit(cb);

	/* 106-bit product */
	unsigned dword mask = 0xFFFFFFFFULL;
	unsigned dword ll = (ma & mask) * (mb & mask);
	unsigned dword mid = (ma & mask) * (mb >> 32) + (ma >> 32) * (mb & mask) + (ll >> 32);
	unsigned dword ph = (ma >> 32) * (mb >> 32) + (mid >> 32);
	unsigned dword pl = (mid << 32) | (ll & mask);
	word ep = ea + eb;

	/* put both leading bits at bit 125 */
	while ((ph >> 61) == 0) {
		ph = (ph << 1) | (pl >> 63);
		pl <<= 1;
		ep--;
	}
	unsigned dword ch = mc << 9;
	unsigned dword cl = 0;
	ec -= 73;

	unsigned dword ps = (ab ^ bb) >> 63;
	unsigned dword cs = cb >> 63;

	/* x is the larger magnitude, y the smaller */
	unsigned dword xh, xl, yh, yl, sign;
	word ex, ey;
	if (ep > ec || (ep == ec && (ph > ch || (ph == ch && pl >= cl)))) {
		xh = ph; xl = pl; ex = ep; sign = ps;
		yh = ch; yl = cl; ey = ec;
	} else {
		xh = ch; xl = cl; ex = ec; sign = cs;
		yh = ph; yl = pl; ey = ep;
	}

	yh, yl = __shrjam(yh, yl, ex - ey);

	if (ps == cs) {
		unsigned dword sum = xl + yl;
		xh += yh + (sum < xl ? 1 : 0);
		xl = sum;
	} else {
		xh -= yh + (xl < yl ? 1 : 0);
		xl -= yl;
	}

	if ((xh | xl) == 0) return(0.0);

	word top = 127;
	while (((top >= 64 ? xh >> (top - 64) : xl >> top) & 1) == 0) top--;

	/* exponent of the last kept bit */
	word q = ex + top - 52;
	if (q < -1074) q = -1074;
	word sh = q - ex;

	unsigned dword m;
	if (sh > 1) {
		/* keep two extra bits: half and sticky */
		unsigned dword h, l;
		h, l = __shrjam(xh, xl, sh - 2);
		m = l >> 2;
		if ((l & 3) == 3 || ((l & 3) == 2 && (m & 1) != 0)) m++;
	} else if (sh == 1) {
		m = (xl >> 1) | (xh << 63);
		if ((xl & 1) != 0 && (m & 1) != 0) m++;
	} else m = xl << -sh;

	if (m == (unsigned dword)1 << 53) {
		m >>= 1;
		q++;
	}

	unsigned dword r;
	if (m < (unsigned dword)1 << 52) r = m; /* zero or subnormal */
	else if (q + 1075 >= 2047) r = (unsigned dword)2047 << 52;
	else r = ((unsigned dword)(q + 1075) << 52) | (m - ((unsigned dword)1 << 52));
	r |= sign << 63;

	return(*(double *)&r);
}
