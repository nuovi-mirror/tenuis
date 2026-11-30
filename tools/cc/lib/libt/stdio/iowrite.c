#include <libt/memory.h>
#include <libt/error.h>

bool iowrite (word stream, const byte *buff, word bytes) {
	if (stream != tstdout && stream != tstderr) 
		error(terrcode_ioerr, terrclass_warning, "iowrite", "Invalid Output Stream!");

	word words = align(bytes);
	word nbytes = words * sizeof(word);
	byte pbuff[nbytes];
	copymemb(buff, pbuff, nbytes);
	return riowrite((const word *)pbuff, words);
}
