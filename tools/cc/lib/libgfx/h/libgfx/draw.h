#ifndef __libgfx_draw_h_
#define __libgfx_draw_h_

#include <libt/memory.h>
#include <libgfx/draw.h>

struct surface {
	word *pix;		/* w * h words, row after row */
	signed word w, h;
};

void dr_clear (struct surface *s, word c);
void dr_pixel (struct surface *s, signed word x, signed word y, word c);
void dr_hline (struct surface *s, signed word x, signed word y, signed word w, word c);
void dr_vline (struct surface *s, signed word x, signed word y, signed word h, word c);
void dr_line (struct surface *s, signed word x0, signed word y0, signed word x1, signed word y1, word c);
void dr_rect (struct surface *s, signed word x, signed word y, signed word w, signed word h, word c);
void dr_fill_rect (struct surface *s, signed word x, signed word y, signed word w, signed word h, word c);
void dr_circle (struct surface *s, signed word cx, signed word cy, signed word r, word c);
void dr_fill_circle (struct surface *s, signed word cx, signed word cy, signed word r, word c);
void dr_triangle (struct surface *s, signed word x0, signed word y0, signed word x1, signed word y1, signed word x2, signed word y2, word c);
void dr_fill_triangle (struct surface *s, signed word x0, signed word y0, signed word x1, signed word y1, signed word x2, signed word y2, word c);
/* copy a w * h image; pixels equal to key are transparent */
void dr_sprite (struct surface *s, signed word x, signed word y, const word *img, signed word w, signed word h, word key);
/* 1-bit image up to 32 wide, one word per row, leftmost pixel in the top bit */
void dr_bitmap (struct surface *s, signed word x, signed word y, const word *rows, signed word w, signed word h, word c);

#include <draw/draw.c>

#endif
