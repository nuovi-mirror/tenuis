#ifndef __h_libt_memory_h_
#define __h_libt_memory_h_

word align (word nbytes);
bool copymem (const word *src, word *dst, word words);
bool copymemb (const byte *src, byte *dst, word bytes);
bool setmem (word *dst, word value, word words);
bool setmemb (byte *dst, byte value, word bytes);
bool cmpmem (const word *a, const word *b, word words);
bool cmpmemb (const byte *a, const byte *b, word bytes);

#include <memory/align.c>
#include <memory/copymem.c>
#include <memory/copymemb.c>
#include <memory/setmem.c>
#include <memory/setmemb.c>
#include <memory/cmpmem.c>
#include <memory/cmpmemb.c>

#endif
