#ifndef __libt_h_stdio_
#define __libt_h_stdio_

#define tstdin 0
#define tstdout 1
#define tstderr 2

bool riowrite (const word *data, word words);
bool rioread (byte *data, word words);

bool iowrite (word stream, const byte *data, word bytes);
bool ioread (word stream, byte *data, word bytes);

word print (word stream, const byte *buff);
void sprint (const byte *buff);
bool input (byte *buff, word buffsize);
void inputl (byte *buff, word buffsize);

#include <stdio/iowrite.c>
#include <stdio/ioread.c>
#include <stdio/print.c>
#include <stdio/sprint.c>
#include <stdio/input.c>
#include <stdio/inputl.c>

#endif
