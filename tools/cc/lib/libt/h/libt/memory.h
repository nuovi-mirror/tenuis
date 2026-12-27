#ifndef __h_libt_memory_h_
#define __h_libt_memory_h_

word align (word nbytes);
bool copymem (const word *src, word *dst, word words);
bool copymemb (const byte *src, byte *dst, word bytes);
bool setmem (word *dst, word value, word words);
bool setmemb (byte *dst, byte value, word bytes);
bool cmpmem (const word *a, const word *b, word words);
bool cmpmemb (const byte *a, const byte *b, word bytes);

bool setmem_mask (word *dst, word value, const word *mask, word words);
bool copymem_mask (const word *src, word *dst, word key, word words);
bool setmem_key (word *dst, word value, word key, word words);
bool copymem_key (const word *src, word *dst, word key, word words);
bool setmemb_mask (byte *dst, byte value, const byte *mask, word bytes);
bool copymemb_mask (const byte *src, byte *dst, byte key, word bytes);
bool setmemb_key (byte *dst, byte value, byte key, word bytes);
bool copymemb_key (const byte *src, byte *dst, byte key, word bytes);

#include <memory/align.c>

#endif
