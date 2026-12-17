#include <libt/stdio.h>
#include <libt/numbers.h>

void ira_print(byte *s) { print(tstdout, s); }
void ira_println(byte *s) { print(tstdout, s); print(tstdout, "\n"); }
void ira_printint(word n) { byte b[128]; wordtostr(b, 128, n); print(tstdout, b); }
void ira_read(byte *s, word n) { input(s, n); }
void ira_readline(byte *s, word n) { inputl(s, n); }
