#include <libt/memory.h>

void ira__mem_fill(byte *d, word v, word c) { setmemb(d, v, c); }
void ira__mem_copy(byte *s, byte *d, word n) { copymemb(s, d, n); }
