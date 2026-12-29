#include <libsors/fortuitus.h>
#include <libt/memory.h>
#include <stdlib.h>
#include <stdint.h>

/* XXX please read the header for disclaimers */

/* helper function */
word __random_wrapper (void) {
	bool b = false;
	word rand;

	for (word i = 0; !b || i < 6; i++) b, rand = fortuitus();
	return(rand);
}

int rand (void) {
	return((int)(__random_wrapper() & 0x7FFFFFFF));
}

long random (void) {
	return((long)(__random_wrapper() & 0x7FFFFFFF));
}

void srand (unsigned int seed) {
	word x = (word)seed;
	/* just do anything */
}

void srandom (unsigned int seed) {
	word x = (word)seed;
	/* same as srand */
}

uint32_t arc4random (void) {
	return((uint32_t)__random_wrapper());
}

void arc4random_buf (void *out, size_t bytes) {
	if (out == null) return;
	word words = align(bytes);
	word buff[words];

	bool b = false;
	for (word i = 0; !b || i < 6; i++) b = fortuitus_buff(buff, words);

	copymemb((byte *)buff, out, bytes);
	return;
}

/* uniform in [0, upper) */
uint32_t arc4random_uniform (uint32_t upper) {
	if (upper < 2) return(0);

	/* reject the low 2^32 % upper values, which would bias the result */
	unsigned word min = ((unsigned word)0 - upper) % upper;
	unsigned word r = (unsigned word)__random_wrapper();

	while (r < min) r = (unsigned word)__random_wrapper();
	return((uint32_t)(r % upper));
}
