#include <libt/error.h>

bool iowrite (word stream, const byte *buff, word bytes) {
	__declare4(stream == tstdout || stream == tstderr, terrcode_ioerr, "invalid output stream");
	if (stream == tstdout) return riostdoutwrite(buff, bytes);
	if (stream == tstderr) return rioerrwrite(buff, bytes);

	return riowrite(buff, bytes);
}
