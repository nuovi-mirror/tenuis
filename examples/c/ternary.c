#include <libt/numbers.h>
#include <libt/stdio.h>

enum { K = (3 > 2) ? 10 : 20, M = 0 ? 1 : 2 ? 30 : 40 };

word calls;
word side (word v) { calls++; return v; }

void show (byte *l, word v) {
	byte b[32]; word i;
	for (i = 0; i < 32; i++) b[i] = 0;
	wordtostr(b, 32, v);
	print(tstdout, l); print(tstdout, b); print(tstdout, "\n");
}

word pick (word c, word a, word b) { return c ? a : b; }

void main (void) {
	word x = 5, y = 9, r, arr[M > 0 ? 3 : 1];
	byte bt = 200;
	dword d = 7;
	byte *p = "hello";
	byte *q;

	show("K (want 10)=", K);
	show("M (want 30)=", M);
	show("pick true (want 1)=", pick(1, 1, 2));
	show("pick false (want 2)=", pick(0, 1, 2));
	r = x > y ? x : y;
	show("max (want 9)=", r);
	r = x < y ? x < 3 ? 100 : 200 : 300;
	show("nested right (want 200)=", r);
	r = x > y ? 1 : y > 8 ? 2 : 3;
	show("chain (want 2)=", r);
	calls = 0;
	r = 1 ? side(11) : side(22);
	show("short-circuit r (want 11)=", r);
	show("short-circuit calls (want 1)=", calls);
	r = 0 ? side(11) : side(22);
	show("short-circuit r (want 22)=", r);
	show("calls (want 2)=", calls);
	r = (x == 5 ? bt : 0) + 1;
	show("byte arm (want 201)=", r);
	d = x == 5 ? d : 3;
	show("dword arm (want 7)=", d);
	q = x == 5 ? p : "no";
	print(tstdout, q); print(tstdout, "\n");
	q = x == 6 ? p : null;
	show("null arm (want 1)=", q == null ? 1 : 0);
	show("in index (want 4)=", (p[x == 5 ? 1 : 0] == 'e') ? 4 : 0);
	arr[0] = 8; arr[2] = 6;
	show("as index (want 6)=", arr[x == 5 ? 2 : 0]);
	show("cond is call (want 77)=", side(0) ? 55 : 77);
	show("done ", 1);
}
