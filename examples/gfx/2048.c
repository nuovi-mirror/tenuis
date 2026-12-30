#include <stdio.h>
#include <stdlib.h>
#include <libt/stdio.h>
#include <libt/error.h>
#include <libsors/fortuitus.h>
#include <libgfx/fb.h>
#include <libgfx/draw.h>

#define MAXW 1024
#define MAXH 768

word fb[MAXW * MAXH];
word board[16];
word score;

/* 3x5 digits, one 15-bit number each, top row in the high bits */
word font[10] = {
	31599, 11415, 29671, 29647, 23497,
	31183, 31215, 29257, 31727, 31695
};

void number (struct surface *s, word n, word cx, word cy, word px, word color) {
	word d[12], len = 0, i, x, y, left;

	do { d[len++] = n % 10; n /= 10; } while (n);
	left = cx - (len * 4 - 1) * px / 2;
	for (i = 0; i < len; i++)
		for (y = 0; y < 5; y++)
			for (x = 0; x < 3; x++)
				if (font[d[len - 1 - i]] & (1 << (14 - y * 3 - x)))
					dr_fill_rect(s, left + (i * 4 + x) * px,
						cy + y * px - 5 * px / 2, px, px, color);
}

word tile_color (word v) {
	if (v == 0) return(0xCDC1B4);
	if (v == 2) return(0xEEE4DA);
	if (v == 4) return(0xEDE0C8);
	if (v == 8) return(0xF2B179);
	if (v == 16) return(0xF59563);
	if (v == 32) return(0xF67C5F);
	if (v == 64) return(0xF65E3B);
	if (v < 2048) return(0xEDCC61);
	return(0xEDC22E);
}

/* index of cell i (0 = the edge we push toward) of line n */
word cell (word dir, word n, word i) {
	if (dir == 0) return(n * 4 + i);	/* left */
	if (dir == 1) return(n * 4 + 3 - i);	/* right */
	if (dir == 2) return(i * 4 + n);	/* up */
	return((3 - i) * 4 + n);		/* down */
}

bool move (word dir) {
	word n, i, out, v, last;
	word line[4];
	bool changed = false;

	for (n = 0; n < 4; n++) {
		out = 0;
		last = 0;	/* a tile that can still merge */
		for (i = 0; i < 4; i++) line[i] = 0;
		for (i = 0; i < 4; i++) {
			v = board[cell(dir, n, i)];
			if (v == 0) continue;
			if (v == last) {
				line[out - 1] = v * 2;
				score += v * 2;
				last = 0;
			} else {
				line[out++] = v;
				last = v;
			}
		}

		for (i = 0; i < 4; i++) {
			if (board[cell(dir, n, i)] != line[i]) changed = true;
			board[cell(dir, n, i)] = line[i];
		}
	}

	return(changed);
}

void spawn (void) {
	word empty[16];
	word i, count, r;
	bool b;

	count = 0;
	for (i = 0; i < 16; i++) if (board[i] == 0) empty[count++] = i;
	if (count == 0) return;
	b, r = fortuitus_uniform_biased(count);
	declare(b, "failed to generate random data");
	declare(r >= count, "random index is out of range");
	i = empty[r];
	b, r = fortuitus_uniform_biased(10);
	declare(b, "failed to generate random data");
	declare(r >= 10, "random value is out of range");
	board[i] = r ? 2 : 4;
}

bool stuck (void) {
	word i;

	for (i = 0; i < 16; i++) {
		if (board[i] == 0) return(false);
		if (i % 4 < 3 && board[i] == board[i + 1]) return(false);
		if (i < 12 && board[i] == board[i + 4]) return(false);
	}

	return(true);
}

bool draw (void) {
	struct fbinfo info;
	struct surface s;
	word i, size, gap, tile, ox, oy, x, y, v, px, bg;
	bool won = false;

	if (!fbquery(&info) || info.format != GFX_FBFMT_XRGB8888) return(false);
	s.pix = fb;
	s.w = info.width;
	s.h = info.height;

	for (i = 0; i < 16; i++) if (board[i] >= 2048) won = true;

	/* red background = game over, gold = reached 2048 */
	bg = won ? 0xF5D76E : 0xFAF8EF;
	if (stuck()) bg = 0xC0392B;
	dr_clear(&s, bg);

	size = s.w < s.h - 60 ? s.w : s.h - 60;
	if (size < 40) size = 40;
	gap = size / 40;
	if (gap < 1) gap = 1;
	tile = (size - 5 * gap) / 4;
	size = 4 * tile + 5 * gap;
	ox = (s.w - size) / 2;
	oy = 60 + (s.h - 60 - size) / 2;

	number(&s, score, s.w / 2, 30, 6, 0x776E65);
	dr_fill_rect(&s, ox, oy, size, size, 0xBBADA0);

	for (i = 0; i < 16; i++) {
		x = ox + gap + (i % 4) * (tile + gap);
		y = oy + gap + (i / 4) * (tile + gap);
		v = board[i];
		dr_fill_rect(&s, x, y, tile, tile, tile_color(v));

		if (v) {
			px = tile / 20;		/* fits up to 5 digits */
			if (px < 1) px = 1;
			number(&s, v, x + tile / 2, y + tile / 2, px, v <= 4 ? 0x776E65 : 0xFFFFFF);
		}
	}

	return(fbwrite(fb));
}

void reset (void) {
	word i;

	for (i = 0; i < 16; i++) board[i] = 0;
	score = 0;
	spawn();
	spawn();
}

int main (void) {
	byte key[4];
	word dir;

	reset();
	for (;;) {
		declare(draw(), "failed to draw");

		if (ioread(tstdin_noecho, key, 1) == 0) break;
		if (key[0] == 'q' || key[0] == 'Q') break;
		if (key[0] == 'r' || key[0] == 'R') { reset(); continue; }

		if (key[0] == 'a' || key[0] == 'A') dir = 0;
		else if (key[0] == 'd' || key[0] == 'D') dir = 1;
		else if (key[0] == 'w' || key[0] == 'W') dir = 2;
		else if (key[0] == 's' || key[0] == 'S') dir = 3;
		else continue;

		if (move(dir)) spawn();
	}

	printf("score: %d\n", score);
	return(0);
}
