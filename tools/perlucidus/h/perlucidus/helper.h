#ifndef __perlucidus_helper_h_
#define __perludidus_helper_h_

#include <perlucidus/include.h>

word perludidus_stdio_print (const byte *msg);

word perlucidus_string_len (const byte *str);

#include "runtime/helper/stdio.h"
#include "runtime/helper/string.h"

#endif
