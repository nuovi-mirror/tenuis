/* a scrolling gradient with a white border; close the window to quit */
#include <stdio.h>

void gfx_info (word *out);
word gfx_present (word *buff);
void fps_start (void);

#define MAXW 1024
#define MAXH 768

word fb[MAXW * MAXH];
word frames, fps;

word main (void) {
	word info[4], w, h, x, y, row, c, t;

	fps_start();
	for (t = 0; ; t++) {
		gfx_info(info);
		w = info[0];
		h = info[1];
		if (info[3] != 1) return 1;
		for (y = 0; y < h; y++) {
			row = y * info[2];
			for (x = 0; x < w; x++) {
				c = (((x + t) & 255) << 16) | ((y & 255) << 8) | 128;
				if (x == 0 || y == 0 || x == w - 1 || y == h - 1) c = 0xFFFFFF;
				fb[row + x] = c;
			}
		}
		if (gfx_present(fb)) return 1;
		frames++;
		if (fps) {
			printf("%d FPS\n", fps);
			fps = 0;
		}
	}
	return 0;
}
