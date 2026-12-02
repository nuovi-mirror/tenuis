#ifndef __libc_memory_h_
#define __libc_memory_h_

void *memcpy (void *dst, void *src, size_t len);
void *memset (void *dst, int c, size_t len);
int memcmp (void *a, void *b, size_t len);
char *strcat (char *dst, const char *str);
char *strcpy (char *dst, const char *src);
char *strcmp (const char *a, const char *b);

#include <string/memcpy.c>
#include <string/memset.c>
#include <string/memcmp.c>
#include <string/strcat.c>
#include <string/strcpy.c>
#include <string/strcmp.h>

#endif
