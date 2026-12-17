#include <libt/memory.h>

#define THALLOC_HEAPSIZE 32772
#include <libt/allocators/thalloc.h>

void ira__mem_fill(byte *d, word v, word c) { setmemb(d, v, c); }
void ira__mem_copy(byte *s, byte *d, word n) { copymemb(s, d, n); }
byte *ira__mem_alloc(word s) { return((byte *)thalloc_alloc(s * 4)); }
void ira__mem_free(byte *p) { thalloc_free((word *)p); }
	
