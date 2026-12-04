#ifndef __libc_h_stdlib_
#define __libc_h_stdlib_

void *malloc (size_t size);
void *realloc (void *iptr, size_t size);
void *calloc (size_t n, size_t size);
void free (void *ptr);

#include <stdlib/malloc.c>
#include <stdlib/realloc.c>
#include <stdlib/calloc.c>
#include <stdlib/free.c>

#endif
