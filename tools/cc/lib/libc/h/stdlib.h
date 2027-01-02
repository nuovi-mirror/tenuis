#ifndef __libc_h_stdlib_
#define __libc_h_stdlib_

#include <stdint.h>

#define RAND_MAX UINT_MAX

void *malloc (size_t size);
void *realloc (void *iptr, size_t size);
void *calloc (size_t n, size_t size);
void free (void *ptr);

/* XXX these are not conforming; returns strong ryptographic 
 * random data for libsors/fortuitus in the same way OpenBSD
 * does it, however, it is done here because we are lazy, not
 * for security, and we just don't wana implement the functions */
int rand (void);
void srand (unsigned int seed); /* XXX seed is ignored */
void rand_r (unsigned int *seed);

long random (void);
void srandom (unsigned int seed); /* XXX seed is ignored */

/* XXX these just wrap libsors/fortuitus as well */
uint32_t arc4random (void);
void arc4random_buf (void *buff, size_t bytes);
uint32_t arc4random_uniform (uint32_t upper);

void exit (int code);
void abort (void);

long strtol (const char *p, char **endp, int base);
long long strtoll (const char *p, char **endp, int base);

int atoi (const char *nptr);
long atol (const char *nptr);
long long atoll (const char *nptr);

#include <stdlib/malloc.c>
#include <stdlib/realloc.c>
#include <stdlib/calloc.c>
#include <stdlib/free.c>
#include <stdlib/random.c> /* *rand, *random, arc4random* */
#include <stdlib/exit.c>
#include <stdlib/abort.c>
#include <stdlib/numbers.c>
#include <stdlib/strtol.c>
#include <stdlib/strtoll.c>

#endif
