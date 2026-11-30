#include <libt/memory.h>

bool ioread (word stream, byte *buff, word bytes) {
	bool result = rioread(buff, bytes);
	/* from rioread.asm */

	return result;
}
