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
	return((int)__random_wrapper());
}

long random (void) {
	return((int)__random_wrapper());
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

uint32_t arc4random_uniform (uint32_t upper) {
	word rand = __random_wrapper();

	while (rand > upper) rand = __random_wrapper();
	return((uint32_t)rand);
}
