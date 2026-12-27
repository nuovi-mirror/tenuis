#include <stdio.h>

int failures = 0;

void check(const char *name, int ok) {
	printf("%s %s\n", ok ? "ok  " : "FAIL", name);
	if (!ok) failures++;
}

int main(void) {
	int i = -8, n = 1;
	unsigned int u = 0xFFFFFFF8;
	long long q = -8;
	unsigned long long uq = 0x8000000000000000;

	check("int >> variable", i >> n == -4);
	check("int >> literal", i >> 1 == -4);
	check("constant", (-8 >> 1) == -4);
	check("unsigned", u >> n == 0x7FFFFFFC);
	check("unsigned cast", (unsigned int)i >> 1 == 0x7FFFFFFC);
	check("bit pattern", 0xFFFFFFFF >> 28 == 15);
	check("long long", q >> n == -4);
	check("unsigned long long", uq >> 60 == 8);
	i >>= n;
	check("int >>=", i == -4);
	u >>= n;
	check("unsigned >>=", u == 0x7FFFFFFC);
	return failures;
}
