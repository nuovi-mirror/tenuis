#include <stdio.h>

int main(void) {
	char buff[32];
	snprintf(&buff[0], 32, "%s\n", "Hello, World!");
	printf("%s", buff);
	return 0;
}
