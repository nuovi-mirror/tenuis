#include <libt/numbers.h>
#include <libt/stdio.h>

word failures = 0;

/* wordtostr is signed, so print an unsigned word as (v / 10) then (v % 10) */
void showu(unsigned word v) {
	byte buf[32];
	unsigned dword d = (unsigned dword)v;

	if (d >= 10) {
		wordtostr(buf, 32, (word)(d / 10));
		print(tstdout, buf);
	}
	wordtostr(buf, 32, (word)(d % 10));
	print(tstdout, buf);
}

/* limbs, most significant first */
void show128(uint128 *v) {
	word i;

	for (i = 3; i >= 0; i--) {
		print(tstdout, " ");
		showu(v->w[i]);
	}
}

void check(byte *name, uint128 *got, uint128 *want, unsigned word flag, unsigned word wantflag) {
	word i, ok = 1;

	for (i = 0; i < 4; i++)
		if (got->w[i] != want->w[i]) ok = 0;
	if (flag != wantflag) ok = 0;
	if (!ok) failures++;

	print(tstdout, ok ? "ok   " : "FAIL ");
	print(tstdout, name);
	print(tstdout, ":");
	show128(got);
	print(tstdout, "\n");
}

void main(void) {
	uint128 zero = { { 0, 0, 0, 0 } };
	uint128 one = { { 1, 0, 0, 0 } };
	uint128 max = { { 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF } };
	uint128 low = { { 0xFFFFFFFF, 0, 0, 0 } };
	uint128 next = { { 0, 1, 0, 0 } };
	uint128 r;
	unsigned word f;

	f = uadd128(&r, &low, &one);	check("carry into next limb", &r, &next, f, 0);
	f = uadd128(&r, &max, &one);	check("add wraps", &r, &zero, f, 1);
	f = usub128(&r, &next, &one);	check("borrow from next limb", &r, &low, f, 0);
	f = usub128(&r, &zero, &one);	check("sub wraps", &r, &max, f, 1);
	r = max;
	f = usub128(&r, &r, &r);	check("in place", &r, &zero, f, 0);

	print(tstdout, failures ? "some tests failed\n" : "all tests passed\n");
}
