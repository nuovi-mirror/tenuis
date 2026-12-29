#include <libt/memory.h>

word ioread (word stream, byte *buff, word bytes) {
	/* from rioread.asm and rioread_noecho.asm */
	word result = stream == tstdin_noecho ? rioread_noecho(buff, bytes)
		: rioread(buff, bytes);

	return result;
}
