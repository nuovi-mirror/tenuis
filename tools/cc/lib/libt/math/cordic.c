/* integer CORDIC; angles and results in here are Q3.60 */

#define __Q60_PI     0x3243f6a8885a308dLL
#define __Q60_HALFPI 0x1921fb54442d1847LL
#define __Q60_TWOPI  0x6487ed5110b4611aLL
#define __Q92_TWOPI_LO 1650667846LL	/* what Q60_TWOPI misses, times 2^92 */
#define __Q32_TWOPI  26986075409LL
#define __Q60_K      0x09b74eda8435e5a6LL	/* 1 / CORDIC gain */

/* atan(2^-i) */
global dword __cordic_tab[61] = {
	0x0c90fdaa22168c23ULL, 0x076b19c1586ed3daULL, 0x03eb6ebf25901bacULL,
	0x01fd5ba9aac2f6dcULL, 0x00ffaaddb967ef4eULL, 0x007ff556eea5d893ULL,
	0x003ffeaab776e535ULL, 0x001fffd555bbba97ULL, 0x000ffffaaaaddddcULL,
	0x0007ffff55556eefULL, 0x0003ffffeaaaab77ULL, 0x0001fffffd55555cULL,
	0x0000ffffffaaaaabULL, 0x00007ffffff55555ULL, 0x00003ffffffeaaabULL,
	0x00001fffffffd555ULL, 0x00000ffffffffaabULL, 0x000007ffffffff55ULL,
	0x000003ffffffffebULL, 0x000001fffffffffdULL, 0x0000010000000000ULL,
	0x0000008000000000ULL, 0x0000004000000000ULL, 0x0000002000000000ULL,
	0x0000001000000000ULL, 0x0000000800000000ULL, 0x0000000400000000ULL,
	0x0000000200000000ULL, 0x0000000100000000ULL, 0x0000000080000000ULL,
	0x0000000040000000ULL, 0x0000000020000000ULL, 0x0000000010000000ULL,
	0x0000000008000000ULL, 0x0000000004000000ULL, 0x0000000002000000ULL,
	0x0000000001000000ULL, 0x0000000000800000ULL, 0x0000000000400000ULL,
	0x0000000000200000ULL, 0x0000000000100000ULL, 0x0000000000080000ULL,
	0x0000000000040000ULL, 0x0000000000020000ULL, 0x0000000000010000ULL,
	0x0000000000008000ULL, 0x0000000000004000ULL, 0x0000000000002000ULL,
	0x0000000000001000ULL, 0x0000000000000800ULL, 0x0000000000000400ULL,
	0x0000000000000200ULL, 0x0000000000000100ULL, 0x0000000000000080ULL,
	0x0000000000000040ULL, 0x0000000000000020ULL, 0x0000000000000010ULL,
	0x0000000000000008ULL, 0x0000000000000004ULL, 0x0000000000000002ULL,
	0x0000000000000001ULL
};

/* sin, cos of a Q32.32 angle */
dword, dword __cordic_sincos (dword a) {
	bool neg = a < 0;
	bool flip = false;
	unsigned dword p = (unsigned dword)__Q60_TWOPI;
	unsigned dword m = (unsigned dword)a;
	if (neg) m = (unsigned dword)0 - m;

	/* (|a| * 2^28) mod 2pi, without overflowing */
	m = m % p;
	for (word i = 0; i < 28; i++) {
		m <<= 1;
		if (m >= p) m -= p;
	}

	/* allow for the bits of 2 pi below 2^-60, once per whole turn */
	unsigned dword turns = (unsigned dword)a;
	if (neg) turns = (unsigned dword)0 - turns;
	turns /= (unsigned dword)__Q32_TWOPI;
	unsigned dword fix = (turns * (unsigned dword)__Q92_TWOPI_LO) >> 32;
	if (m < fix) m += p;
	m -= fix;

	dword z = (dword)m;
	if (z > __Q60_PI) z -= __Q60_TWOPI;

	if (z > __Q60_HALFPI) {
		z -= __Q60_PI;
		flip = true;
	} else if (z < -__Q60_HALFPI) {
		z += __Q60_PI;
		flip = true;
	}

	dword x = __Q60_K;
	dword y = 0;
	for (word j = 0; j < 61; j++) {
		dword dx = x >> j;
		dword dy = y >> j;
		if (z >= 0) {
			x -= dy;
			y += dx;
			z -= __cordic_tab[j];
		} else {
			x += dy;
			y -= dx;
			z += __cordic_tab[j];
		}
	}

	if (flip) {
		x = -x;
		y = -y;
	}
	if (neg) y = -y;

	return(y, x);
}

/* atan(y / x) for x > 0, |y| and x below 2^62 */
dword __cordic_atan2 (dword y, dword x) {
	dword m = y < 0 ? -y : y;
	if (x > m) m = x;

	while (m >= (dword)1 << 60) {
		x >>= 1;
		y >>= 1;
		m >>= 1;
	}

	while (m < (dword)1 << 59) {
		x <<= 1;
		y <<= 1;
		m <<= 1;
	}

	dword z = 0;
	for (word i = 0; i < 61; i++) {
		dword dx = x >> i;
		dword dy = y >> i;
		if (y > 0) {
			x += dy;
			y -= dx;
			z += __cordic_tab[i];
		} else {
			x -= dy;
			y += dx;
			z -= __cordic_tab[i];
		}
	}

	return(z);
}

/* floor(sqrt(n)), bit by bit */
unsigned dword __isqrt (unsigned dword n) {
	unsigned dword r = 0;
	unsigned dword bit = (unsigned dword)1 << 62;

	while (bit > n) bit >>= 2;
	while (bit != 0) {
		if (n >= r + bit) {
			n -= r + bit;
			r = (r >> 1) + bit;
		} else r >>= 1;
		bit >>= 2;
	}

	return(r);
}

/* floor(sqrt(hi:lo)), for radicands below 2^124 */
unsigned dword __isqrt128 (unsigned dword hi, unsigned dword lo) {
	unsigned dword root = 0;
	unsigned dword rem = 0;

	for (word i = 0; i < 64; i++) {
		rem = (rem << 2) | (hi >> 62);
		hi = (hi << 2) | (lo >> 62);
		lo <<= 2;
		root <<= 1;

		unsigned dword trial = (root << 1) | 1;
		if (rem >= trial) {
			rem -= trial;
			root |= 1;
		}
	}

	return(root);
}
