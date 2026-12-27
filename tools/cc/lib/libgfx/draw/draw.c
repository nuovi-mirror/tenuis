#include <libgfx/draw.h>

void dr_clear (struct surface *s, word c) {
	setmem(s->pix, c, (word)(s->w * s->h));
}

void dr_pixel (struct surface *s, signed word x, signed word y, word c) {
	if (x >= 0 && y >= 0 && x < s->w && y < s->h)
		s->pix[y * s->w + x] = c;
}

/* one blit instruction per span: everything filled goes through here */
void dr_hline (struct surface *s, signed word x, signed word y, signed word w, word c) {
	if (y < 0 || y >= s->h) return;
	if (x < 0) { w += x; x = 0; }
	if (w > s->w - x) w = s->w - x;
	if (w > 0) setmem(s->pix + y * s->w + x, c, (word)w);
}

void dr_vline (struct surface *s, signed word x, signed word y, signed word h, word c) {
	word *p;
	signed word step;

	if (x < 0 || x >= s->w) return;
	if (y < 0) { h += y; y = 0; }
	if (h > s->h - y) h = s->h - y;
	if (h <= 0) return;
	step = s->w;
	p = s->pix + y * step + x;
	for (; h > 0; h--, p += step) *p = c;
}

void dr_line (struct surface *s, signed word x0, signed word y0, signed word x1, signed word y1, word c) {
	signed word dx, dy, sx, sy, err, e2, w, h;

	w = s->w;
	h = s->h;
	/* entirely off one side */
	if ((x0 < 0 && x1 < 0) || (x0 >= w && x1 >= w) ||
	    (y0 < 0 && y1 < 0) || (y0 >= h && y1 >= h)) return;

	if (y0 == y1) {
		dr_hline(s, x0 < x1 ? x0 : x1, y0, (x0 < x1 ? x1 - x0 : x0 - x1) + 1, c);
		return;
	}
	if (x0 == x1) {
		dr_vline(s, x0, y0 < y1 ? y0 : y1, (y0 < y1 ? y1 - y0 : y0 - y1) + 1, c);
		return;
	}

	dx = x1 > x0 ? x1 - x0 : x0 - x1;
	dy = y1 > y0 ? y0 - y1 : y1 - y0;	/* negative */
	sx = x0 < x1 ? 1 : -1;
	sy = y0 < y1 ? 1 : -1;
	err = dx + dy;

	if (x0 >= 0 && x0 < w && x1 >= 0 && x1 < w &&
	    y0 >= 0 && y0 < h && y1 >= 0 && y1 < h) {
		/* fully visible: walk a pointer, no bounds checks */
		word *p;
		word *end;
		signed word row;

		row = sy * w;
		p = s->pix + y0 * w + x0;
		end = s->pix + y1 * w + x1;
		for (;;) {
			*p = c;
			if (p == end) break;
			e2 = err + err;
			if (e2 >= dy) { err += dy; p += sx; }
			if (e2 <= dx) { err += dx; p += row; }
		}
		return;
	}

	for (;;) {
		dr_pixel(s, x0, y0, c);
		if (x0 == x1 && y0 == y1) break;
		e2 = err + err;
		if (e2 >= dy) { err += dy; x0 += sx; }
		if (e2 <= dx) { err += dx; y0 += sy; }
	}
}

void dr_rect (struct surface *s, signed word x, signed word y, signed word w, signed word h, word c) {
	if (w <= 0 || h <= 0) return;
	dr_hline(s, x, y, w, c);
	dr_hline(s, x, y + h - 1, w, c);
	dr_vline(s, x, y, h, c);
	dr_vline(s, x + w - 1, y, h, c);
}

void dr_fill_rect (struct surface *s, signed word x, signed word y, signed word w, signed word h, word c) {
	word *p;
	signed word step;

	/* clip once, then one blit per row */
	if (x < 0) { w += x; x = 0; }
	if (y < 0) { h += y; y = 0; }
	if (w > s->w - x) w = s->w - x;
	if (h > s->h - y) h = s->h - y;
	if (w <= 0 || h <= 0) return;
	step = s->w;
	p = s->pix + y * step + x;
	for (; h > 0; h--, p += step) setmem(p, c, (word)w);
}

void dr_circle (struct surface *s, signed word cx, signed word cy, signed word r, word c) {
	signed word x, y, err;

	if (r < 0) return;
	x = r;
	y = 0;
	err = 1 - r;
	while (x >= y) {
		dr_pixel(s, cx + x, cy + y, c);
		dr_pixel(s, cx - x, cy + y, c);
		dr_pixel(s, cx + x, cy - y, c);
		dr_pixel(s, cx - x, cy - y, c);
		dr_pixel(s, cx + y, cy + x, c);
		dr_pixel(s, cx - y, cy + x, c);
		dr_pixel(s, cx + y, cy - x, c);
		dr_pixel(s, cx - y, cy - x, c);
		y++;
		if (err < 0) err += 2 * y + 1;
		else { x--; err += 2 * (y - x) + 1; }
	}
}

void dr_fill_circle (struct surface *s, signed word cx, signed word cy, signed word r, word c) { 
	signed word x, y, limit;

	if (r < 0) return;
	x = r;
	limit = r * r + r;
	for (y = 0; y <= r; y++) {
		while (x * x + y * y > limit) x--;
		dr_hline(s, cx - x, cy + y, 2 * x + 1, c);
		if (y) dr_hline(s, cx - x, cy - y, 2 * x + 1, c);
	}
}

void dr_triangle (struct surface *s, signed word x0, signed word y0, signed word x1, signed word y1, signed word x2, signed word y2, word c) {
	dr_line(s, x0, y0, x1, y1, c);
	dr_line(s, x1, y1, x2, y2, c);
	dr_line(s, x2, y2, x0, y0, c);
}

void dr_fill_triangle (struct surface *s, signed word x0, signed word y0, signed word x1, signed word y1, signed word x2, signed word y2, word c) {
	signed word t, y, end, a, b, lo, hi;

	/* sort by y */
	if (y0 > y1) { t = y0; y0 = y1; y1 = t; t = x0; x0 = x1; x1 = t; }
	if (y1 > y2) { t = y1; y1 = y2; y2 = t; t = x1; x1 = x2; x2 = t; }
	if (y0 > y1) { t = y0; y0 = y1; y1 = t; t = x0; x0 = x1; x1 = t; }

	if (y0 == y2) {		/* flat: a single span */
		lo = x0 < x1 ? x0 : x1;
		if (x2 < lo) lo = x2;
		hi = x0 > x1 ? x0 : x1;
		if (x2 > hi) hi = x2;
		dr_hline(s, lo, y0, hi - lo + 1, c);
		return;
	}

	y = y0 < 0 ? 0 : y0;
	end = y2 >= s->h ? s->h - 1 : y2;
	for (; y <= end; y++) {
		a = x0 + (x2 - x0) * (y - y0) / (y2 - y0);	/* long edge */
		if (y < y1) b = x0 + (x1 - x0) * (y - y0) / (y1 - y0);
		else if (y2 != y1) b = x1 + (x2 - x1) * (y - y1) / (y2 - y1);
		else b = x1;
		if (a > b) { t = a; a = b; b = t; }
		dr_hline(s, a, y, b - a + 1, c);
	}
}

void dr_sprite (struct surface *s, signed word x, signed word y, const word *img, signed word w, signed word h, word key) {
	signed word stride, step;
	word *p;

	stride = w;
	if (x < 0) { img -= x; w += x; x = 0; }
	if (y < 0) { img -= y * stride; h += y; y = 0; }
	if (w > s->w - x) w = s->w - x;
	if (h > s->h - y) h = s->h - y;
	if (w <= 0 || h <= 0) return;
	step = s->w;
	p = s->pix + y * step + x;
	for (; h > 0; h--, p += step, img += stride)
		copymem_mask(img, p, key, (word)w);
}

void dr_bitmap (struct surface *s, signed word x, signed word y, const word *rows, signed word w, signed word h, word c) {
	signed word skip, step;
	word bits;
	word *p;

	skip = 0;
	if (w > 32) w = 32;
	if (x < 0) { skip = -x; w += x; x = 0; }
	if (y < 0) { rows -= y; h += y; y = 0; }
	if (w > s->w - x) w = s->w - x;
	if (h > s->h - y) h = s->h - y;
	if (w <= 0 || h <= 0) return;
	step = s->w;
	p = s->pix + y * step + x;
	for (; h > 0; h--, p += step, rows++) {
		bits = *rows << (word)skip;
		setmem_mask(p, c, &bits, (word)w);
	}
}
