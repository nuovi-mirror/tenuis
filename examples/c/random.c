#include <stdlib.h>
#include <stdio.h>

int main (void) {
	word n;
	arc4random_buf(&n, 1);

	printf("%s: %lu\n", "arc4random", arc4random());
	printf("%s: %lu\n", "random", random());
	printf("%s: %lu\n", "rand", rand());
	printf("%s: %lu\n", "arc4random_uniform(4000)", arc4random_uniform(4000));
	printf("%s: %lu\n", "arc4random_buf(&n, 1)", n);
	return 0;
}
