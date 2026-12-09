#include <libt/stdio.h>
#include <perlucidus/include.h>

word perlucidus_stdio_print (struct system *system, const byte *msg) {
	if (msg == null) return(0);
	word len = perlucidus_string_len(system, msg);
	return(iowrite(tstdout, msg, len));
}
