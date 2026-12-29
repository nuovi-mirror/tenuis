#ifndef __libt_h_stdio_
#define __libt_h_stdio_

#define tstdin 0
#define tstdout 1
#define tstderr 2
#define tstdin_noecho 3

bool riowrite (const byte *data, word bytes);
bool riostdoutwrite (const byte *data, word bytes);
bool rioerrwrite (const byte *data, word bytes);
word rioread (byte *data, word bytes);
word rioread_noecho (byte *data, word bytes);

bool iowrite (word stream, const byte *data, word bytes);
word ioread (word stream, byte *data, word bytes);

word print (word stream, const byte *buff);
void sprint (const byte *buff);
word input (byte *buff, word buffsize);
word inputl (byte *buff, word buffsize);

#include <stdio/iowrite.c>
#include <stdio/ioread.c>
#include <stdio/print.c>
#include <stdio/sprint.c>
#include <stdio/input.c>
#include <stdio/inputl.c>

#endif
