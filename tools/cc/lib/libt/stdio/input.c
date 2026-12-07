#include <libt/stdio.h>
#include <libt/memory.h>

bool input (byte *out, word bytes) {
	byte ibuff[bytes];
	byte buff[bytes];
	word o = 0;
	word result = ioread(tstdout, ibuff, bytes);
	copymemb(ibuff, buff, bytes);

	for (word i = 0; i < bytes; i++) {
		if (buff[i] == 8 || buff[i] == 127) {
			if (o > 0) {
				o--;
				byte erase[] = { 8, ' ', 0 };
				iowrite(tstdout, erase, 3);
			}

			continue;
		}

		out[o] = buff[i];
		o++;
	}

	if (result != 0) return(true);
	else return(false);
}
