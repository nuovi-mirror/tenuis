#include <libt/string.h>
#include <string.h>

/* XXX copied from pebble's platform/freestand/cmpstr.c
 * also nuovi license, v3 or later - https://pebblevm.org */

int strcmp (const char *str1, const char *str2)
{
        const unsigned char *p1 = (const unsigned char *)str1;
        const unsigned char *p2 = (const unsigned char *)str2;

        while (*p1 && *p1 == *p2) {
                ++p1; 
		++p2;
	}

        return (word)(*p1 > *p2) - (word)(*p2 > *p1);
}

