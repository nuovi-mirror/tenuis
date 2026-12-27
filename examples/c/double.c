#include <libt/stdio.h>

word failures = 0;

void say (byte *s) { print(tstdout, s); }

/* a dword as 16 hex digits */
void showhex (dword v) {
	byte *digits = "0123456789ABCDEF";
	byte buff[17];
	word i;

	for (i = 0; i < 16; i++) buff[i] = digits[(word)((v >> (60 - i * 4)) & 15)];
	buff[16] = 0;
	say(buff);
}

/* the 64 bits of a double, and back. A union is how to look at them */
union bits { double d; dword u; };

dword bitsof (double d) {
	union bits b;

	b.d = d;
	return b.u;
}

/* compares the bits, so 0.0 and -0.0 are different, and a NaN is equal to itself */
void check (byte *name, double got, double want) {
	if (bitsof(got) == bitsof(want)) {
		say("ok   ");
		say(name);
		say("\n");
		return;
	}
	failures++;
	say("FAIL ");
	say(name);
	say(": got ");
	showhex(bitsof(got));
	say(", want ");
	showhex(bitsof(want));
	say("\n");
}

/* a condition, as 1.0 or 0.0 */
double truth (bool b) {
	if (b) return 1.0;
	return 0.0;
}

double fact (word n) {
	if (n <= 1) return 1.0;
	return n * fact(n - 1);
}

struct sample { word id; double x; double y; };

word main (void) {
	double a = 0.1, b = 0.2, zero = 0.0;
	double nan = zero / zero;
	double inf = 1.0 / zero;
	double t[3] = { 1.5, 2.5, 3.0 };
	double sum = 0.0;
	double *p = t;
	struct sample s;
	word i, w = 3000000000;

	/* the arithmetic is IEEE 754: 0.1 + 0.2 is not 0.3 */
	check("0.1 + 0.2", a + b, 0.30000000000000004);
	check("a * 10", a * 10, 1.0);
	check("1 / 3", 1.0 / 3, 0.3333333333333333);
	check("division by zero", inf, 1.0 / zero);
	check("negative zero", -zero, -0.0);
	check("nan", nan, nan);

	/* a comparison with a NaN is false, except != */
	check("nan == nan", truth(nan == nan), 0.0);
	check("nan != nan", truth(nan != nan), 1.0);
	check("nan < 1", truth(nan < 1.0), 0.0);
	check("nan >= 1", truth(nan >= 1.0), 0.0);
	check("!(nan < 1)", truth(!(nan < 1.0)), 1.0);
	check("-0.0 == 0.0", truth(-zero == zero), 1.0);
	check("inf > 1e300", truth(inf > 1e300), 1.0);

	/* a cast follows the signedness of the integer type */
	check("(double)word", (double)w, -1294967296.0);
	check("(double)unsigned word", (double)(unsigned word)w, 3000000000.0);
	check("an int constant", 7 * 0.5, 3.5);

	/* a double to an integer truncates; one too big saturates, and NaN is 0 */
	check("(word)3.99", (double)(word)3.99, 3.0);
	check("(word)nan", (double)(word)nan, 0.0);
	check("(dword)1e30", (double)(dword)1e30, 9223372036854775808.0);
	check("(unsigned dword)1e30", (double)(unsigned dword)1e30, 18446744073709551616.0);
	check("(word)-3.99", (double)(word)-3.99, -3.0);

	/* memory */
	for (i = 0; i < 3; i++) sum += p[i];
	check("an array", sum, 7.0);
	s.id = 1;
	s.x = 0.5;
	s.y = s.x * 3;
	check("a struct", s.x + s.y, 2.0);
	check("sizeof", (double)sizeof(struct sample), 20.0);

	/* calls */
	check("fact(18)", fact(18), 6402373705728000.0);

	if (failures) say("some checks failed\n");
	return failures;
}
