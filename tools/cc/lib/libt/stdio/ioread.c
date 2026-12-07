#include <libt/memory.h>

word ioread (word stream, byte *buff, word bytes) {
	word result = rioread(buff, bytes);
	/* from rioread.asm */

	return result;
}
