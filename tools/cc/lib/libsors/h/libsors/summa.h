#ifndef __libsors_summa_h_
#define __libsors_summa_h_

/* start with crc = 0; pass the last result back in to continue */
word crc32 (word crc, const byte *buff, word len);

#include <summa/crc32.c>

#endif
