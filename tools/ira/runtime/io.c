#include <libt/stdio.h>
#include <libt/numbers.h>

void rt_str(byte *s) { print(tstdout, s); }
void rt_space(void) { print(tstdout, " "); }
void rt_newline(void) { print(tstdout, "\n"); }
void rt_int(word v) { byte b[128]; wordtostr(b, 128, v); print(tstdout, b); }
