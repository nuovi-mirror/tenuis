#include <libsors/fortuitus.h>

bool, unsigned word fortuitus (void) {
	unsigned word buff;
	bool b = fortuitus_buff(&buff, 1);
	return(b, buff);
}

bool, unsigned word fortuitus_uniform (unsigned word upper) {
	if (upper < 2) return(false, 0);
	bool b; unsigned word r, min;

	/* reject the low 2^32 % upper values, which would bias the result */
	min = ((unsigned word)0 - upper) % upper;
	b, r = fortuitus();
	if (!b) return(false, 0);

	while (r < min) {
		b, r = fortuitus();
		if (!b) return(false, 0);
	}

	return(true, (unsigned word)(r % upper));
}

/* XXX may be biased; use if that is okay */
bool, unsigned word fortuitus_uniform_biased (unsigned word upper) {
	if (upper < 2) return(false, 0);

	bool b; unsigned word r;
	b, r = fortuitus();
	if (!b) return(false, 0);

	return(true, ((unsigned word)r % (unsigned word)upper));
}
