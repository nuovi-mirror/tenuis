#include <stdio.h>
#include <string.h>

/* ISO memcpy() test */

int main(void) {
	char src[32];
	char dst[32];
	word failed = 0;
	word total = 0;

	for (word i = 0; i < 32; i++) src[i] = (byte)(i + 1);

	for (word so = 0; so < 4; so++)
	for (word dof = 0; dof < 4; dof++)
	for (word len = 0; len <= 16; len++) {
		for (word i = 0; i < 32; i++) dst[i] = 0;

		memcpy(dst + dof, src + so, len);
		total++;

		/* check every byte, so stray writes are caught too */
		for (word i = 0; i < 32; i++) {
			byte want = 0;
			if (i >= dof && i < dof + len) want = src[so + i - dof];

			if (dst[i] != want) {
				if (failed < 5)
					printf("FAIL src+%u dst+%u len=%u at byte %u\n", so, dof, len, i);
				failed++;
				break;
			}
		}
	}

	printf("%u of %u cases failed\n", failed, total);
	return failed != 0;
}
