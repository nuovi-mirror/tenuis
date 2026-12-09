#ifndef __libt_h_string_
#define __libt_h_string_

word lenofstr (const byte *str);
bool copystr (const byte *src, byte *dst);
word appendstr (byte *dst, const byte *src); /* XXX swapped internally; use src then dst */
byte *strindex (const byte *p, byte c);
bool, word cmpstr (const byte *a, const byte *b);

byte asciiupper (byte c);
byte asciilower (byte c);

#include <string/lenofstr.c>
#include <string/copystr.c>
#include <string/appendstr.c>
#include <string/strindex.c>
#include <string/cmpstr.c>
#include <string/asciiupper.c>
#include <string/asciilower.c>

#endif
