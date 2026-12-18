#ifndef __ira_memory_h_
#define __ira_memory_h_

void ira__mem_fill(byte *d, word v, word c);
void ira__mem_copy(byte *s, byte *d, word n);
byte *ira__mem_alloc(word s);
void ira__mem_free(byte *p);

#include "runtime/memory.c"

#endif	
