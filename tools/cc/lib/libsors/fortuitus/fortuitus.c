#include <libsors/fortuitus.h>

bool, word fortuitus (void) {
	word buff;
	bool b = fortuitus_buff(&buff, 1);
	return(b, buff);
}
