#ifndef __libt_atomics_h_
#define __libt_atomics_h_

word atomic_cas (word *p, word expect, word desire);
word atomic_load (word *p);
void atomic_store (word *p, word v);
word atomic_xchg (word *p, word new);
word atomic_add (word *p, word by);

#endif
