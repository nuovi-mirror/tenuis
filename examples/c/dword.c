#include <libt/stdio.h>

word failures = 0;

/* XXX a few cases will fail since extending to a dword follows the
 * ISO behavior now */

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

void check (byte *name, dword got, dword want) {
	if (got == want) {
		say("ok   ");
		say(name);
		say("\n");
		return;
	}
	failures++;
	say("FAIL ");
	say(name);
	say(": got ");
	showhex(got);
	say(", want ");
	showhex(want);
	say("\n");
}

dword fact (dword n) {
	if (n <= 1) return 1;
	return n * fact(n - 1);
}

dword fib (word n) {
	dword a = 0, b = 1, t;
	word i;

	for (i = 0; i < n; i++) {
		t = a + b;
		a = b;
		b = t;
	}
	return a;
}

struct pair { dword x; word n; dword y; };

word main (void) {
	dword a = 0x123456789ABCDEF0;
	dword big = 5000000000;
	dword max = 0x7FFFFFFFFFFFFFFF;
	dword t[3] = { 1, 5000000000, 0x123456789ABCDEF0 };
	dword sum = 0;
	struct pair p;
	word w = 0xFFFFFFFF;
	word i, flag = 0;

	check("20!", fact(20), 2432902008176640000);
	check("fib(90)", fib(90), 2880067194370816120);
	check("add a constant", a + big, 0x12345679C4C2D0F0);
	check("mixed operators", a * 3 / 7 % 1000003, 0x7CE92);
	check("wraps around", max + 1, 0x8000000000000000);
	check("a word is zero extended", w, 0xFFFFFFFF);
	check("__sext extends the sign", __sext(w), 0xFFFFFFFFFFFFFFFF);
	check("shift right", a >> 32, 0x12345678);
	check("shift left", a << 8, 0x3456789ABCDEF000);
	check("shift right by a word", a >> (w - 0xFFFFFFDF), 0x12345678);
	check("logical shift", 0x8000000000000000 >> 60, 0x8);
	check("arithmetic shift", __sar(0x8000000000000000, 60), 0xFFFFFFFFFFFFFFF8);
	check("narrowing to a word", (dword)(word)a, 0x9ABCDEF0);

	if (big > w) flag = 1;
	check("compare with a word", flag, 1);

	for (i = 0; i < 3; i++) sum += t[i];
	check("an array", sum, 0x12345679C4C2D0F1);

	p.x = big;
	p.n = 7;
	p.y = p.x * 2;
	check("a struct", p.x + p.y, 15000000000);
	check("sizeof", sizeof(struct pair), 20);

	if (failures) say("some checks failed\n");
	return failures;
}
