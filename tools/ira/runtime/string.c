#include <libt/numbers.h>

word ira__str_fromint(byte *o, word n, word v) { 
	word x;
	bool b;
	b, x = wordtostr(o, n, v);
	if (b) return(x);
	else return(0);
}

word ira__str_toint(byte *s) { 
	word x;
	bool b;
	b, x = strtoword((const byte *)s);
	if (b) return(x);
	else return(0);
}


word ira__str_fromfloat(byte *o, word n, double v) {
	byte t[24];
	word i = 0, k, j, e = 0, d;
	bool eneg = false, sci = false, neg = false;
	dword ip, fr;

	if (n == 0) return 0;

	if (v != v) {
		if (n < 4) { o[0] = (byte)0; return 0; }
		o[0] = 'n'; o[1] = 'a'; o[2] = 'n'; o[3] = (byte)0;
		return 3;
	}

	if (v < 0.0) { neg = true; v = -v; }

	if (v > 3.402823466e38) {
		if (n < 4) { o[0] = (byte)0; return 0; }
		o[0] = 'i'; o[1] = 'n'; o[2] = 'f'; o[3] = (byte)0;
		return 3;
	}

	if (neg) {
		if (i + 1 >= n) { o[0] = (byte)0; return 0; }
		o[i++] = '-';
	}

	if (v != 0.0 && (v >= 1.0e15 || v < 1.0e-5)) {
		sci = true;
		while (v >= 10.0) { v = v / 10.0; e++; }
		while (v < 1.0) { v = v * 10.0; e++; eneg = true; }
	}

	ip = (dword)v;
	fr = (dword)((v - (double)ip) * 1000000.0 + 0.5);

	if (fr >= (dword)1000000) {
		ip++;
		fr -= (dword)1000000;
	}

	if (sci && ip >= (dword)10) {
		ip = (dword)1;
		fr = (dword)0;
		if (eneg) e--; else e++;
		if (e == 0) eneg = false;
	}

	k = 0;
	do {
		t[k] = (byte)(48 + (word)(ip % (dword)10));
		k++;
		ip = ip / (dword)10;
	} while (ip > (dword)0);

	while (k > 0) {
		k--;
		if (i + 1 >= n) { o[0] = (byte)0; return 0; }
		o[i++] = t[k];
	}

	if (i + 1 >= n) { o[0] = (byte)0; return 0; }
	o[i++] = '.';

	for (j = 0; j < 6; j++) {
		t[5 - j] = (byte)(48 + (word)(fr % (dword)10));
		fr = fr / (dword)10;
	}

	for (j = 0; j < 6; j++) {
		if (i + 1 >= n) { o[0] = (byte)0; return 0; }
		o[i++] = t[j];
	}

	if (sci) {
		if (i + 2 >= n) { o[0] = (byte)0; return 0; }
		o[i++] = 'e';
		o[i++] = eneg ? '-' : '+';

		k = 0;
		do {
			t[k] = (byte)(48 + e % 10);
			k++;
			e = e / 10;
		} while (e > 0);

		while (k > 0) {
			k--;
			if (i + 1 >= n) { o[0] = (byte)0; return 0; }
			o[i++] = t[k];
		}
	}

	o[i] = (byte)0;

	/* trim trailing zeros */
	if (sci) {
		d = i;
		while (d > 0 && o[d - 1] != 'e') d--;

		k = i - d;
		for (j = 0; j < k; j++) t[j] = o[d + j];

		o[d] = (byte)0;
		i = d;
	}

	if (i > 0) i--;

	while (i > 0 && o[i] == '0' && o[i - 1] != '.') {
		o[i] = (byte)0;
		i--;
	}

	if (sci) {
		for (j = 0; j < k; j++) {
			o[i + 1 + j] = t[j];
		}
		i = i + k + 1;
		o[i] = (byte)0;
	}

	return i;
}

