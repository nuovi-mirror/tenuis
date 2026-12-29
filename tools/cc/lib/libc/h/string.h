#ifndef __libc_memory_h_
#define __libc_memory_h_

void *memcpy (void *dst, const void *src, size_t len);
void *memmove (void *dst, const void *src, size_t len);
void *memset (void *dst, int c, size_t len);
int memcmp (const void *a, const void *b, size_t len);
char *strcat (char *dst, const char *str);
char *strcpy (char *dst, const char *src);
int strcmp (const char *a, const char *b);
size_t strlen (const char *str);
char *strchr (const char *s, int c);

#include <string/memcpy.c>
#include <string/memmove.c>
#include <string/memset.c>
#include <string/memcmp.c>
#include <string/strcat.c>
#include <string/strcpy.c>
#include <string/strcmp.c>
#include <string/strlen.c>
#include <string/strchr.c>

#endif
