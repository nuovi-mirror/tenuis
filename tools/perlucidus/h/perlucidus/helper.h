#ifndef __perlucidus_helper_h_
#define __perludidus_helper_h_

#include <perlucidus/include.h>

word perlucidus_stdio_print (struct system *system, const byte *msg);

word perlucidus_string_len (struct system *system, const byte *str);

word perlucidus_convert_string_to_integer (struct system *system, const byte *str);
word perlucidus_convert_integer_to_string (struct system *system, word integer, byte *out, word outsize);

#endif
