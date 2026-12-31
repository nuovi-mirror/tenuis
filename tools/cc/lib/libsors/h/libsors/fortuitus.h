#ifndef __libsors_fortuitus_h_
#define __libsors_fortuitus_h_

bool fortuitus_buff (unsigned word *buff, word len);
bool, unsigned word fortuitus (void);

bool, unsigned word fortuitus_uniform_biased (unsigned word upper); /* XXX biased */
bool, unsigned word fortuitus_uniform (unsigned word upper); /* XXX unbiased */

unsigned word fortuitus_nofail (void);
unsigned word fortuitus_uniform_biased_nofail (unsigned word upper); /* XXX biased */
unsigned word fortuitus_uniform_nofail (unsigned word upper); /* XXX unbiased */

#include <fortuitus/fortuitus.c>

#endif
