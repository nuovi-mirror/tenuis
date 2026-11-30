#include <libt/numbers.h>
#include <libt/stdio.h>

enum shape { CIRCLE = 1, SQUARE, TRIANGLE };

struct point { word x; word y; };

struct item {
	enum shape kind;
	struct point at;
	byte name[8];
	struct item *next;
};

union bits { word w; byte b[4]; };

struct item items[3] = {
	{ CIRCLE,   { 1, 2 }, "ring" },
	{ SQUARE,   { 3, 4 }, "box" },
	{ TRIANGLE, { 5, 6 }, "tri" }
};

void show(byte *label, word v) {
	byte buff[32];
	word i;

	for (i = 0; i < 8; i++) buff[i] = 0;
	wordtostr(buff, 32, v);
	print(tstdout, label);
	print(tstdout, buff);
	print(tstdout, "\n");
}

void main(void) {
	struct item *it;
	union bits u;
	word i, sum = 0;

	for (i = 0; i < 2; i++) items[i].next = &items[i + 1];
	items[2].next = null;

	for (it = items; it != null; it = it->next) {
		print(tstdout, it->name);
		show(" kind ", it->kind);
		sum += it->at.x + it->at.y;
	}
	show("sum of coordinates: ", sum);
	show("sizeof(struct item): ", sizeof(struct item));

	u.w = 0x01020304;
	show("top byte of the word: ", u.b[0]);
}
