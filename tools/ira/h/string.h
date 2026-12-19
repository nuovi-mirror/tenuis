#ifndef __ira_string_h_
#define __ira_string_h_

word ira__str_fromint(byte *o, word n, word v); 
word ira__str_toint(byte *s);
word ira__str_fromfloat(byte *o, word n, double v, word p);

#include "runtime/string.c"

#endif
