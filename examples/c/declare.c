#include <libt/error.h>
#include <libt/stdio.h>

int main(int argc, char **argv) {
	declare(argc > 1, "Expected at least one argument");
	declare(0 < -1);
	sprint(argv[0]);
	return 0;
}
