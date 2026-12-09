#include <stdlib.h>
#include <stdio.h>

int main (void) {
	word n;
	arc4random_buf(&n, 1);

	printf("%s: %d\n", "arc4random", arc4random());
	printf("%s: %d\n", "random", random());
	printf("%s: %d\n", "rand", rand());
	printf("%s: %d\n", "arc4random_uniform(4000)", arc4random_uniform(4000));
	printf("%s: %d\n", "arc4random_buf(&n, 1)", n);
	return 0;
}
