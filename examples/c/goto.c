#include <libt/numbers.h>
#include <libt/stdio.h>

word failures = 0;

void say (byte *s) { print(tstdout, s); }

void num (byte *label, word v) {
	byte b[32]; word i;
	for (i = 0; i < 32; i++) b[i] = 0;
	wordtostr(b, 32, v);
	say(label); say(b); say("\n");
}

word streq (byte *a, byte *b) {
	word i = 0;
	while (a[i] != 0 && a[i] == b[i]) i++;
	return a[i] == b[i] ? 1 : 0;
}

void check (byte *what, word got, word want) {
	if (got != want) { failures++; say("FAIL "); num(what, got); }
}

/* forward and backward jumps */
word count_to (word n) {
	word i = 0;
again:
	if (i >= n) goto finish;
	i++;
	goto again;
finish:
	return i;
}

/* leaving nested loops */
word find_pair (word target) {
	word i, j, found = 0;

	for (i = 0; i < 10; i++)
		for (j = 0; j < 10; j++)
			if (i * j == target && i > 1) { found = i * 100 + j; goto out; }
out:
	return found;
}

/* a label as the body of an if, and at the end of a block */
word labelled_body (word x) {
	word r = 0;

	if (x > 0)
		goto positive;
	r = 1;
	goto end;
positive:
	r = 2;
end:
	return r;
}

/* jumping into the middle of a switch case and between blocks */
word mixed (word x) {
	word r = 0;

	switch (x) {
	case 1: r += 1; goto tail;
	case 2: r += 20;
	tail:
		r += 300;
		break;
	default: r = 9;
	}
	{
		goto skip;
		r = 12345;
	}
skip:
	return r;
}

/* the same label names in different functions, and in a recursive one */
word fact (word n) {
	word r;

	if (n <= 1) goto base;
	r = n * fact(n - 1);
	goto done;
base:
	r = 1;
done:
	return r;
}

/* a label before a closing brace */
void trailing (void) {
	goto last;
last:
}

/* __func__ */
byte *whoami (void) { return __func__; }

byte *with_block (word x) {
	if (x) {
		byte *s = __func__;
		return s;
	}
	return __func__;
}

word main (void) {
	check("count_to", count_to(7), 7);
	check("find_pair", find_pair(12), 206);
	check("find_pair none", find_pair(1000), 0);
	check("labelled_body +", labelled_body(5), 2);
	check("labelled_body 0", labelled_body(0), 1);
	check("mixed 1", mixed(1), 301);
	check("mixed 2", mixed(2), 320);
	check("mixed 7", mixed(7), 9);
	check("fact", fact(5), 120);
	trailing();

	check("__func__ whoami", streq(whoami(), "whoami"), 1);
	check("__func__ nested", streq(with_block(1), "with_block"), 1);
	check("__func__ twice", streq(with_block(0), "with_block"), 1);
	check("__func__ main", streq(__func__, "main"), 1);
	say(__func__); say(" -> "); say(whoami()); say("\n");

	if (failures == 0) say("all goto and __func__ tests passed\n");
	return failures;
}
