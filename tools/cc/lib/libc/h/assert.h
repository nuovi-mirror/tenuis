#ifndef __libc_assert_h_
#define __libc_assert_h_

#include <stdio.h>
#include <stdlib.h>

#define assert(statement) \
	if (!(statement)) { \
		printf("assert failed: %s\n", #statement); \
		abort(); \
	}

#endif
