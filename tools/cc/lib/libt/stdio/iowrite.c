#include <libt/error.h>

bool iowrite (word stream, const byte *buff, word bytes) {
	if (stream != tstdout && stream != tstderr) 
		error(terrcode_ioerr, terrclass_warning, "iowrite", "Invalid Output Stream!");

	if (stream == tstdout) return riostdoutwrite(buff, bytes);

	return riowrite(buff, bytes);
}
