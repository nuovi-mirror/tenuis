#include <stdlib.h>
#include <errno.h>
#include <limits.h>

long long strtoll (const char *nptr, char **end, int base) {
	const char *p = (const char *)nptr;
	bool neg = false, any = false, over = false;
	unsigned long long n = 0, limit;
	unsigned long d;

	while (*p == ' ' || (*p >= 9 && *p <= 13)) p++;
	if (*p == '-' || *p == '+') neg = *p++ == '-';
	if ((base == 0 || base == 16) && p[0] == '0' && (p[1] | 32) == 'x' && ((p[2] >= '0' && p[2] <= '9') || ((p[2] | 32) >= 'a' && (p[2] | 32) <= 'f'))) {
		p += 2;
		base = 16;
	}

	if (base == 0) base = *p == '0' ? 8 : 10;
	if (base < 2 || base > 36) {
		errno = EINVAL;
		if (end) *end = (char *)nptr;
		return 0;
	}

	limit = neg ? (unsigned long long)0 - (unsigned long long)LLONG_MIN : (unsigned long long)LLONG_MAX;
	for (;; p++) {
		if (*p >= '0' && *p <= '9') d = *p - '0';
		else if ((*p | 32) >= 'a' && (*p | 32) <= 'z') d = (*p | 32) - 'a' + 10;
		else break;
		if (d >= base) break;
		any = true;
		if (n > (limit - d) / base) over = true;
		else n = n * base + d;
	}

	if (end) *end = (char *)(any ? p : (const char *)nptr);
	if (over) {
		errno = ERANGE;
		n = limit;
	}

	return (long long)(neg ? (unsigned long long)0 - n : n);
}
