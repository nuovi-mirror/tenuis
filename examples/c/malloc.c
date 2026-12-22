#include <stdlib.h>
#include <string.h>
#include <stdio.h>

int
main(void) {
	void *p = malloc(32);
	const char *d = "Hello, World!";
	memcpy(p, d, strlen(d) + 1);
	printf("%s\n", p);

	void *r = realloc(p, 48);
	printf("%s\n", r);
	free(p);
	return 0;
}
