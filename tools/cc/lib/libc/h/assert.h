#ifndef __libc_assert_h_
#define __libc_assert_h_

#include <stdio.h>
#include <stdlib.h>

#ifdef NDEBUG
#define assert(statement)
#else
#define assert(statement) \
	if (!(statement)) { \
		fprintf(stderr, "assert failed: %s\n", #statement); \
		abort(); \
	}
#endif

#endif
