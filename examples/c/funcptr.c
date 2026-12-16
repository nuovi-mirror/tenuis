#include <libt/numbers.h>
#include <libt/stdio.h>

typedef word (*unop)(word);
typedef word (*binop)(word, word);
typedef void (*action)(word);
typedef dword (*dfn)(dword);
typedef double (*ffn)(double);

word fails, checks;

void check (byte *what, word got, word want) {
	byte b[32];
	word i;

	checks = checks + 1;
	if (got == want) return;
	fails = fails + 1;
	for (i = 0; i < 32; i++) b[i] = 0;
	wordtostr(b, 32, got);
	print(tstdout, "FAIL "); print(tstdout, what); print(tstdout, ": got "); print(tstdout, b); print(tstdout, "\n");
}

word add (word a, word b) { return a + b; }
word sub (word a, word b) { return a - b; }
word mul (word a, word b) { return a * b; }
word inc (word a) { return a + 1; }
word dbl (word a) { return a * 2; }
word neg (word a) { return 0 - a; }

word hits;
void bump (word a) { hits = hits + a; }

word apply (binop f, word x, word y) { return f(x, y); }
word twice (word (*f)(word), word x) { return f(f(x)); }
unop choose (word k) { return k ? dbl : inc; }

/* recursion through a pointer: locals must survive the call */
unop self;
word sumto (word n) {
	word keep = n;
	if (n == 0) return 0;
	return self(n - 1) + keep;
}

unop evenp, oddp;
word is_even (word n) { if (n == 0) return 1; return oddp(n - 1); }
word is_odd (word n) { if (n == 0) return 0; return evenp(n - 1); }

dfn dself;
dword dsum (dword n) {
	dword keep = n * 3;

	if (n == 0) return 0;
	return dself(n - 1) + keep;
}

ffn fself;
double fsum (double x) {
	double keep = x + 1.0;

	if (x < 1.0) return 0.0;
	return fself(x - 1.0) + keep;
}

struct ops { binop f; unop g; action on; };
struct ops gops = { mul, dbl, bump };
binop table[3] = { add, mul, sub };
word (*gp)(word) = inc;

word pressure (unop f, word x) {
	word a = x, b = x * 2, c = x * 3, d = x * 4, e = x * 5, g = x * 6, h = x * 7, i = x * 8;

	return f(x) + a + b + c + d + e + g + h + i;
}

void main (void) {
	word (*fp)(word, word) = add;
	binop g = &sub;
	unop u = inc;
	unop *pu = &u;
	word (* const cf)(word) = dbl;
	struct ops o;
	struct ops *po = &o;
	word i, tot = 0;

	check("call", fp(3, 4), 7);
	check("typedef and &f", g(10, 4), 6);
	check("(*fp)()", (*fp)(1, 1), 2);
	fp = mul;
	check("reassign", fp(6, 7), 42);
	check("compare equal", fp == mul, 1);
	check("compare not equal", fp != add, 1);
	check("as condition", fp ? 1 : 0, 1);
	fp = null;
	check("null", !fp, 1);

	check("as argument", apply(add, 5, 6), 11);
	check("parameter declarator", twice(dbl, 3), 12);
	check("returned pointer", choose(1)(5), 10);
	check("returned pointer 0", choose(0)(5), 6);
	check("through a pointer to one", (*pu)(3), 4);
	*pu = dbl;
	check("stored through it", u(3), 6);
	check("const pointer", cf(4), 8);

	o.f = add; o.g = neg; o.on = bump;
	hits = 0;
	po->on(5);
	gops.on(7);
	check("void call through a member", hits, 12);
	check("member", o.f(2, 3), 5);
	check("member by pointer", po->g(4), -4);
	check("initialised struct", gops.f(4, 5), 20);
	check("initialised global", gp(9), 10);
	for (i = 0; i < 3; i++) tot = tot + table[i](i + 2, 10);
	check("table", tot, 12 + 30 + (4 - 10));

	self = sumto;
	check("recursion", self(5), 15);
	evenp = is_even; oddp = is_odd;
	check("mutual recursion", evenp(10) + oddp(7) * 10, 11);
	dself = dsum;
	check("dword recursion", (word)dsum(5), 45);
	fself = fsum;
	check("double recursion", (word)fsum(5.0), 20);
	check("pressure value", pressure(inc, 2), 3 + 2 + 4 + 6 + 8 + 10 + 12 + 14 + 16);
	check("cast", ((unop)(word)dbl)(7), 14);
	check("sizeof", sizeof(unop), 4);

	if (fails) print(tstdout, "funcptr: FAILED\n");
	else print(tstdout, "funcptr: all passed\n");
}
