#include <libgfx/fb.h>
#include <libgfx/draw.h>

#define W 720
#define H 576

word pixels[W * H];
word ball[64];
word arrow[8] = {0x18000000, 0x3C000000, 0x7E000000, 0xFF000000, 0x18000000, 0x18000000, 0x18000000, 0x18000000};

word main (void) {
	struct surface s;
	struct fbinfo info;
	signed word i;

	while (true) {
		if(!fbquery(&info)) return(1);
		if (info.width != W || info.height != H) return(1);

		s.pix = pixels;
		s.w = W;
		s.h = H;

		for (i = 0; i < 64; i++) ball[i] = ((i % 8 - 4) * (i % 8 - 4) + (i / 8 - 4) * (i / 8 - 4) < 15) ? 0xFFD040 : 0;

		dr_clear(&s, 0x101828);
		dr_fill_rect(&s, 16, 16, 80, 56, 0xC04040);
		dr_rect(&s, 12, 12, 88, 64, 0xFFFFFF);
		dr_fill_circle(&s, 160, 48, 34, 0x40A060);
		dr_circle(&s, 160, 48, 40, 0xFFFFFF);
		dr_fill_triangle(&s, 260, 12, 222, 82, 306, 70, 0x4070D0);
		dr_triangle(&s, 260, 12, 222, 82, 306, 70, 0xFFFFFF);

		for (i = 0; i <= 160; i += 16) dr_line(&s, 16, 100, 150, 90 + i, 0x60E0E0);
		for (i = 0; i < 5; i++) dr_sprite(&s, 180 + i * 16, 120, ball, 8, 8, 0);
		for (i = 0; i < 5; i++) dr_bitmap(&s, 180 + i * 16, 140, arrow, 8, 8, 0xFF80C0);

		/* clipping: these hang off the edges */
		dr_fill_circle(&s, 320, 240, 50, 0x8050A0);
		dr_fill_rect(&s, -20, 215, 90, 60, 0xD08030);
		dr_line(&s, -50, 180, 370, 200, 0xFFFF60);
		gfx_present(pixels);
	}
}
