#include <stdio.h>
#include <string.h>

/* ISO memcmp() test */

int main(void) {
	char a[32];
	char b[32];
	word failed = 0;
	word total = 0;

	for (word so = 0; so < 4; so++)
	for (word dof = 0; dof < 4; dof++)
	for (word len = 0; len <= 12; len++)
	for (word diff = 0; diff <= len; diff++) {
		/* identical padding, so comparing the wrong range looks equal */
		for (word i = 0; i < 32; i++) { a[i] = 1; b[i] = 1; }
		for (word i = 0; i < len; i++) {
			a[so + i] = (byte)(i + 10);
			b[dof + i] = (byte)(i + 10);
		}

		/* diff == len means the ranges stay equal */
		if (diff < len) b[dof + diff] = 99;

		int r = memcmp(a + so, b + dof, len);
		bool ok;
		if (diff == len) ok = (r == 0);
		else ok = (r < 0);	/* 99 is larger than any byte in a */
		total++;

		if (!ok) {
			if (failed < 5)
				printf("FAIL a+%u b+%u len=%u diff=%u\n", so, dof, len, diff);
			failed++;
		}
	}

	printf("%u of %u cases failed\n", failed, total);
	return failed != 0;
}
