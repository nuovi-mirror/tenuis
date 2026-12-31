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

unsigned word fortuitus_nofail (void) {
	bool b;
	unsigned word x;

	while (true) {
		b, x = fortuitus();
		if (b) break;
	}

	return(x);
}

unsigned word fortuitus_uniform_nofail (unsigned word upper) {
	bool b;
	unsigned word x;

	if (upper < 2) return(1);

	while (true) {
		b, x = fortuitus_uniform(upper);
		if (b) break;
	}

	return(x);
}

unsigned word fortuitus_uniform_biased_nofail (unsigned word upper) {
	bool b;
	unsigned word x;

	if (upper < 2) return(1);

	while (true) {
		b, x = fortuitus_uniform_biased(upper);
		if (b) break;
	}

	return(x);
}
