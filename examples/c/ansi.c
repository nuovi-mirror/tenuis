#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int 
main(void) {
	void *ptr = malloc(32);
	strcpy(ptr, "Hello, World!");
	printf("%s\n", ptr);
	free(ptr);
	return 0;
}
