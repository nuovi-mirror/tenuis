#include <libt/numbers.h>
#include <libt/stdio.h>

word total = 40;

void show(byte *label, word v) {
	byte buff[32];
	word i;

	for (i = 0; i < 32; i++) buff[i] = 0;
	wordtostr(buff, 32, v);
	print(tstdout, label);
	print(tstdout, buff);
	print(tstdout, "\n");
}

void inc(word *p) { *p += 1; }
void setb(byte *p, byte v) { *p = v; }

void swap(word *a, word *b) {
	word t = *a;

	*a = *b;
	*b = t;
}

void main(void) {
	word n = 3, m = 8;
	byte b = 'a';
	word *ptr = &n;

	*ptr = 10;
	inc(&n);
	show("n: ", n);

	swap(&n, &m);
	show("n after swap: ", n);
	show("m after swap: ", m);

	setb(&b, 'z');
	show("b: ", b);

	inc(&total);
	show("total: ", total);
}
