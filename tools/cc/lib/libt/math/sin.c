#include <libt/math.h>

/* the first 1280 bits of 1/(2 pi), most significant word first */
global unsigned word __inv2pi[40] = {
	0x28be60dbU, 0x9391054aU, 0x7f09d5f4U, 0x7d4d3770U, 0x36d8a566U,
	0x4f10e410U, 0x7f9458eaU, 0xf7aef158U, 0x6dc91b8eU, 0x909374b8U,
	0x01924bbaU, 0x82746487U, 0x3f877ac7U, 0x2c4a69cfU, 0xba208d7dU,
	0x4baed121U, 0x3a671c09U, 0xad17df90U, 0x4e64758eU, 0x60d4ce7dU,
	0x272117e2U, 0xef7e4a0eU, 0xc7fe25ffU, 0xf7816603U, 0xfbcbc462U,
	0xd6829b47U, 0xdb4d9fb3U, 0xc9f2c26dU, 0xd3d18fd9U, 0xa797fa8bU,
	0x5d49eeb1U, 0xfaf97c5eU, 0xcf41ce7dU, 0xe294a4baU, 0x9afed7ecU,
	0x47e35742U, 0x1580cc11U, 0xbf1edaeaU, 0xfc33ef08U, 0x26bd0d87U
};

/* For finite a > pi/4, returns q and r with a = q*(pi/2) + r (mod 2 pi)
 * and |r| <= pi/4. Payne-Hanek: exact for any magnitude. */
word, double __rempio2 (double a) {
	unsigned dword bits = *(unsigned dword *)&a;
	word e = (word)((bits >> 52) & (unsigned dword)0x7ff) - 1075;
	unsigned dword m = (bits & (((unsigned dword)1 << 52) - 1)) | ((unsigned dword)1 << 52);

	/* words above i0 only contribute whole turns */
	word i0 = e > 0 ? e / 32 : 0;

	unsigned word v[11];
	unsigned word lo[11];
	unsigned word hi[11];
	for (word i = 0; i < 11; i++) v[i] = i < 7 ? __inv2pi[i0 + 6 - i] : 0;

	__ubmul1(lo, v, (unsigned word)m, 11);
	__ubmul1(hi, v, (unsigned word)(m >> 32), 11);
	for (word j = 10; j > 0; j--) hi[j] = hi[j - 1];
	hi[0] = 0;
	__ubadd(lo, lo, hi, 11);

	/* take the 128 bits below the binary point */
	word point = 32 * (i0 + 7) - e;
	unsigned word f[4];		/* f[0] is least significant */
	for (word n = 0; n < 4; n++) {
		word pos = point - 128 + 32 * n;
		word wd = pos / 32;
		word sh = pos % 32;
		f[n] = sh == 0 ? lo[wd] : (lo[wd] >> sh) | (lo[wd + 1] << (32 - sh));
	}

	/* nearest quarter turn */
	unsigned word q = (f[3] + 0x20000000U) >> 30;
	f[3] -= q << 30;

	bool neg = (f[3] >> 31) != 0;
	if (neg) {
		unsigned dword c = 1;
		for (word k = 0; k < 4; k++) {
			c += (unsigned dword)(~f[k]);
			f[k] = (unsigned word)c;
			c >>= 32;
		}
	}

	double t = 0.0;
	for (word d = 0; d < 4; d++) t = (t + (double)(dword)f[d]) * (1.0 / 4294967296.0);
	if (neg) t = -t;

	double r = t * 6.283185307179586 + t * 2.4492935982947064e-16;
	return((word)q, r);
}

/* Taylor series, |r| <= pi/4 */
double __ksin (double r) {
	double z = r * r;
	double p = -1.0/6 + z * (1.0/120 + z * (-1.0/5040 + z * (1.0/362880 + z *
		(-1.0/39916800 + z * (1.0/6227020800.0 + z * (-1.0/1307674368000.0 + z *
		(1.0/355687428096000.0)))))));
	return(r + r * z * p);
}

double __kcos (double r) {
	double z = r * r;
	double p = 1.0/24 + z * (-1.0/720 + z * (1.0/40320 + z * (-1.0/3628800 + z *
		(1.0/479001600 + z * (-1.0/87178291200.0 + z * (1.0/20922789888000.0 + z *
		(-1.0/6402373705728000.0)))))));
	double h = 0.5 * z;
	double w = 1.0 - h;
	return(w + (((1.0 - w) - h) + z * z * p));
}

/* sin(a + quarter * pi/2), for a >= 0 */
double __sinq (double a, word quarter) {
	word q = 0;
	double r = a;

	if (a > 0.7853981633974483) q, r = __rempio2(a);

	q = (q + quarter) & 3;
	double s = (q & 1) != 0 ? __kcos(r) : __ksin(r);
	return((q & 2) != 0 ? -s : s);
}

double fpsine (double a) {
	if (a - a != 0.0) return(NAN);	/* infinity or NaN */
	if (a == 0.0) return(a);	/* keeps -0 */
	if (a < 0.0) return(-__sinq(-a, 0));
	return(__sinq(a, 0));
}

/* Q32.32 */
dword dwsine (dword a) {
	dword s, c;
	s, c = __cordic_sincos(a);
	return((s + ((dword)1 << 27)) >> 28);
}

/* Q16.16 */
word wsine (word a) {
	dword s, c;
	s, c = __cordic_sincos(__sext(a) << 16);
	return((word)((s + ((dword)1 << 43)) >> 44));
}

double fpasine (double a) {
	if (!(a >= -1.0 && a <= 1.0)) return(NAN);
	if (a == 1.0) return(PI / 2.0);
	if (a == -1.0) return(-PI / 2.0);
	return(fpatan(a / fpsqrt((1.0 - a) * (1.0 + a))));
}

/* asin of a Q32.32 value, result in Q3.60; 0 outside [-1, 1] */
dword __asin60 (dword a) {
	dword one = (dword)1 << 32;

	if (a > one || a < -one) return(0);
	if (a == one) return(__Q60_HALFPI);
	if (a == -one) return(-__Q60_HALFPI);

	dword u = a < 0 ? -a : a;
	unsigned dword p = (unsigned dword)(one - u);
	unsigned dword q = (unsigned dword)(one + u);

	/* (1 - u) * (1 + u) = 1 - a*a, exactly, as 128 bits */
	unsigned dword lo = p * (q & 0xFFFFFFFFULL);
	unsigned dword hi = 0;
	if ((q >> 32) != 0) {
		unsigned dword t = lo;
		lo += p << 32;
		hi = (p >> 32) + (lo < t ? 1 : 0);
	}

	/* scale up by 2^(2*s) so the square root keeps its precision */
	word s = 0;
	while (hi < (unsigned dword)1 << 58) {
		hi = (hi << 2) | (lo >> 62);
		lo <<= 2;
		s++;
	}

	dword x = (dword)__isqrt128(hi, lo);	/* sqrt(1 - a*a) * 2^(32+s) */
	dword y = u;

	if (s > 29) {
		x >>= s - 29;
		y <<= 29;
	} else y <<= s;
	dword z = __cordic_atan2(y, x);
	return(a < 0 ? -z : z);
}

dword dwasine (dword a) { return((__asin60(a) + ((dword)1 << 27)) >> 28); }
word wasine (word a) { return((word)((__asin60(__sext(a) << 16) + ((dword)1 << 43)) >> 44)); }
