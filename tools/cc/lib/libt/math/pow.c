#include <libt/math.h>

double fppow (double x, double t) {
	if (t == 0.0 || x == 1.0) return(1.0);

	/* small integral powers by repeated squaring */
	if (t >= -64.0 && t <= 64.0 && (double)(word)t == t) {
		word n = (word)t;
		if (n < 0) n = -n;

		double r = 1.0;
		double b = x;
		while (n > 0) {
			if ((n & 1) != 0) r *= b;
			n >>= 1;
			if (n > 0) b *= b;
		}

		if (t > 0.0) return(r);
		if (r != 0.0 && r - r == 0.0) return(1.0 / r);
	}

	return(fpexp(t, x));
}

/* wraps on overflow, like *; a negative power truncates toward zero */
dword dwpow (dword x, dword t) {
	if (t < 0) {
		if (x == 1) return(1);
		if (x == -1) {
			if ((t & 1) != 0) return(-1);
			return(1);
		}

		return(0);
	}

	unsigned dword r = 1;
	unsigned dword b = (unsigned dword)x;
	while (t > 0) {
		if ((t & 1) != 0) r *= b;
		b *= b;
		t >>= 1;
	}

	return((dword)r);
}

word wpow (word x, word t) {
	return((word)dwpow(__sext(x), __sext(t)));
}
