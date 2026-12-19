#include <libt/numbers.h>

#define __DTS_LIMBS 40		/* 1280 bits, the widest value needed is ~1135 */
#define __DTS_LOG10_2 0.30102999566398114

/* r = 2^k, in n limbs */
void __dtspow2 (unsigned word *r, word k, word n) {
	word i;

	for (i = 0; i < n; i++) r[i] = 0;
	r[k / 32] = (unsigned word)1 << (k % 32);
}

/* r = f, in n limbs */
void __dtsload (unsigned word *r, unsigned dword f, word n) {
	word i;

	for (i = 0; i < n; i++) r[i] = 0;
	r[0] = (unsigned word)f;
	r[1] = (unsigned word)(f >> 32);
}

/* a = a * 10^k, k >= 0, in n limbs */
void __dtsscale (unsigned word *a, word k, word n) {
	unsigned word m;
	word c, i;

	while (k > 0) {
		c = k < 9 ? k : 9;
		m = 1;
		for (i = 0; i < c; i++) m = m * 10;
		__ubmul1(a, a, m, n);
		k = k - c;
	}
}

bool, word doubletostr (byte *o, word n, double v, word precision) {
	byte t[40];
	byte dg[24];
	byte xe[4];
	unsigned word r[__DTS_LIMBS];
	unsigned word s[__DTS_LIMBS];
	unsigned word mp[__DTS_LIMBS];
	unsigned word mm[__DTS_LIMBS];
	unsigned word u[__DTS_LIMBS];
	unsigned dword bits, f, frac, x64, low, half;
	word be, p, e, ue, sh, bl, top, est, k, nd, nl, rb, sb, len, d, c, x, i;
	bool neg, asym, even, tc1, tc2;
	double q;

	if (n == 0) return(false, 0);

	bits = *(unsigned dword *)&v;
	neg = ((bits >> 63) != (unsigned dword)0);
	be = (word)((bits >> 52) & (unsigned dword)0x7ff);
	frac = bits & (((unsigned dword)1 << 52) - (unsigned dword)1);
	len = 0;

	if (be == 0x7ff) {
		if (frac != (unsigned dword)0) {
			t[len++] = 'n'; t[len++] = 'a'; t[len++] = 'n';
		} else {
			if (neg) t[len++] = '-';
			t[len++] = 'i'; t[len++] = 'n'; t[len++] = 'f';
		}
	} else if (be == 0 && frac == (unsigned dword)0) {
		if (neg) t[len++] = '-';
		t[len++] = '0'; t[len++] = '.'; t[len++] = '0';
	} else {
		p = precision;
		if (p < 1 || p > 53) p = 53;

		/* v = f * 2^e exactly */
		if (be == 0) {
			f = frac;
			e = -1074;
		} else {
			f = frac | ((unsigned dword)1 << 52);
			e = be - 1075;
		}

		/* round f to p significant bits, ties to even */
		bl = 0;
		for (x64 = f; x64 != (unsigned dword)0; x64 >>= 1) bl++;
		ue = e + bl - p;
		if (ue < -1074) ue = -1074;
		sh = ue - e;

		if (sh > 0) {
			half = (unsigned dword)1 << (sh - 1);
			low = f & ((half << 1) - (unsigned dword)1);
			f >>= sh;
			e = ue;
			if (low > half || (low == half && (f & (unsigned dword)1) != (unsigned dword)0)) f++;
			if (f == ((unsigned dword)1 << p)) {
				f >>= 1;
				e++;
			}
		}

		/* an even mantissa owns its rounding boundaries */
		even = ((f & (unsigned dword)1) == (unsigned dword)0);

		/* at a power of two the gap below is half the gap above */
		asym = (f == ((unsigned dword)1 << (p - 1)) && e > -1074);

		bl = 0;
		for (x64 = f; x64 != (unsigned dword)0; x64 >>= 1) bl++;
		top = e + bl - 1;
		q = (double)(top + 1100) * __DTS_LOG10_2 + (400.0 - 1100.0 * __DTS_LOG10_2 - 1.0e-10);
		est = (word)q;
		if ((double)est < q) est++;
		est = est - 400;

		x = (est < 0 ? -est : est);
		x = (x * 7) / 2 + 1;
		rb = 72 + (e >= 0 ? e : (est < 0 ? x : 0));
		sb = 16 + (e < 0 ? -e : 0) + (est > 0 ? x : 0);
		nl = ((rb > sb ? rb : sb) + 31) / 32;
		if (nl > __DTS_LIMBS) nl = __DTS_LIMBS;

		/* v = r/s, with the interval half-widths m+ and m- over s */
		__dtsload(r, f, nl);

		if (e >= 0) {
			if (asym) {
				__ubshl(r, e + 2, nl);
				__dtspow2(s, 2, nl);
				__dtspow2(mp, e + 1, nl);
				__dtspow2(mm, e, nl);
			} else {
				__ubshl(r, e + 1, nl);
				__dtspow2(s, 1, nl);
				__dtspow2(mp, e, nl);
				__dtspow2(mm, e, nl);
			}
		} else {
			if (asym) {
				__ubshl(r, 2, nl);
				__dtspow2(s, 2 - e, nl);
				__dtspow2(mp, 1, nl);
				__dtspow2(mm, 0, nl);
			} else {
				__ubshl(r, 1, nl);
				__dtspow2(s, 1 - e, nl);
				__dtspow2(mp, 0, nl);
				__dtspow2(mm, 0, nl);
			}
		}


		if (est >= 0) {
			__dtsscale(s, est, nl);
		} else {
			__dtsscale(r, -est, nl);
			__dtsscale(mp, -est, nl);
			__dtsscale(mm, -est, nl);
		}

		__ubadd(u, r, mp, nl);
		c = __ubcmp(u, s, nl);
		if ((even ? (c >= 0) : (c > 0)) && __ubcmp(r, s, nl) >= 0) {
			k = est + 1;
		} else {
			k = est;
			__ubmul1(r, r, 10, nl);
			__ubmul1(mp, mp, 10, nl);
			__ubmul1(mm, mm, 10, nl);
		}

		/* digits: value = 0.d1d2d3... * 10^k */
		nd = 0;
		for (;;) {
			d = 0;
			while (__ubcmp(r, s, nl) >= 0) {
				__ubsub(r, r, s, nl);
				d++;
			}

			c = __ubcmp(r, mm, nl);
			tc1 = even ? (c <= 0) : (c < 0);
			__ubadd(u, r, mp, nl);
			c = __ubcmp(u, s, nl);
			tc2 = even ? (c >= 0) : (c > 0);

			if (!tc1 && !tc2 && nd < 22) {
				dg[nd++] = (byte)d;
				__ubmul1(r, r, 10, nl);
				__ubmul1(mp, mp, 10, nl);
				__ubmul1(mm, mm, 10, nl);
				continue;
			}

			/* both digits fit: take the nearer, an exact tie goes to even */
			if (tc1 && tc2) {
				__ubadd(u, r, r, nl);
				c = __ubcmp(u, s, nl);
				if (c > 0 || (c == 0 && (d & 1) != 0)) d++;
			} else if (tc2) {
				d++;
			}

			if (d > 9) {
				/* the first digit rounded up into the next power of ten */
				dg[0] = 1;
				nd = 1;
				k++;
			} else {
				dg[nd++] = (byte)d;
			}

			break;
		}

		/* lay the digits out as d.ddd * 10^x */
		x = k - 1;
		if (neg) t[len++] = '-';

		if (x >= -5 && x < 15) {
			if (x < 0) {
				t[len++] = '0';
				t[len++] = '.';
				for (i = 0; i < -x - 1; i++) t[len++] = '0';
				for (i = 0; i < nd; i++) t[len++] = (byte)(48 + dg[i]);
			} else {
				for (i = 0; i <= x; i++) t[len++] = (byte)(48 + (i < nd ? dg[i] : 0));
				t[len++] = '.';
				if (nd > x + 1) {
					for (i = x + 1; i < nd; i++) t[len++] = (byte)(48 + dg[i]);
				} else {
					t[len++] = '0';
				}
			}
		} else {
			t[len++] = (byte)(48 + dg[0]);
			t[len++] = '.';
			if (nd > 1) {
				for (i = 1; i < nd; i++) t[len++] = (byte)(48 + dg[i]);
			} else {
				t[len++] = '0';
			}

			t[len++] = 'e';
			if (x < 0) {
				t[len++] = '-';
				x = -x;
			} else {
				t[len++] = '+';
			}

			c = 0;
			do {
				xe[c++] = (byte)(48 + x % 10);
				x = x / 10;
			} while (x > 0);

			while (c > 0) t[len++] = xe[--c];
		}
	}

	if (len + 1 > n) {
		o[0] = (byte)0;
		return(false, 0);
	}

	for (i = 0; i < len; i++) o[i] = t[i];
	o[len] = (byte)0;

	return(true, len);
}
