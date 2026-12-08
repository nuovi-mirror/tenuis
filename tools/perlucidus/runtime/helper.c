#include <libt/stdio.h>
#include <libt/string.h>
#include <perlucidus/include.h>

word perlucidus_stdio_print (const byte *msg) {
	if (msg == null) return(0);
	word len = perlucidus_string_len(msg);
	return (iowrite(tstdout, msg, len));
}

word perlucidus_string_len (const byte *string) {
	if (string == null) return(0);
	return(lenofstr(string));
}
