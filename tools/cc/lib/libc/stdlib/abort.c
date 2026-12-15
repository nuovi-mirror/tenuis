#include <stdlib.h>
#include <stdio.h>

void __abort (const byte *func, word line) {
	printf("abort: function %s, line %d\n", func, line);
	exit(1);
}

#define abort()	__abort(__func__, __LINE__);
