#include <libt/stdio.h>

word inputl (byte *buff, word buffsize) {
	if (buffsize == 0) return(0);

	byte ch;
	word i = 0;

	while (i < buffsize - 1) {
		if (!ioread(tstdin, &ch, 1)) break;

		if (ch == '\n') break;
		if (ch == '\r') break;

		if (ch == 8 || ch == 127) {
			if (i > 0) {
				i--;
				byte erase[] = { 8, ' ', 8 };
				iowrite(tstdout, erase, 3);
			}

			continue;
		}

		buff[i] = ch;
		i++;
	}


	buff[i] = '\0';
	return(i);
}
