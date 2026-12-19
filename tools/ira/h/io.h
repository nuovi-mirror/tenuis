#ifndef __ira_io_h_
#define __ira_io_h_

void ira__io_print(byte *s);
void ira__io_println(byte *s);
void ira__io_printint(word n);
void ira__io_read(byte *s, word n);
void ira__io_readline(byte *s, word n);
void ira__io_printfloat(double x, word p);

#include "runtime/io.c"

#endif
