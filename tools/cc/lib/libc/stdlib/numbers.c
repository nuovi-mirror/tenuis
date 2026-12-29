#include <stdlib.h>

/* skips leading space, takes a sign, stops at the first non-digit */
int atoi (const char *nptr) {
	const byte *p = (const byte *)nptr;
	bool neg = false;
	unsigned word n = 0;

	while (*p == ' ' || (*p >= 9 && *p <= 13)) p++;

	if (*p == '-' || *p == '+') {
		neg = *p == '-';
		p++;
	}

	while (*p >= '0' && *p <= '9') {
		n = n * 10 + (*p - '0');
		p++;
	}

	return((int)(neg ? (unsigned word)0 - n : n));
}
