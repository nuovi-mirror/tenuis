/* a scrolling gradient with a white border; close the window to quit */
#include <stdio.h>
#include <libgfx/fb.h>
#include <libt/vm.h>

#define MAXW 800
#define MAXH 800

word fb[MAXW * MAXH];
word frames, fps;

void fps_tick (struct timer_info *info, byte *arg) {
	fps = frames;
	frames = 0;
	timer_init(1000, fps_tick, null);
}

word main (void) {
	word w, h, x, y, row, c, t;
	struct fbinfo info;

	timer_init(1000, fps_tick, null);

	for (t = 0; ; t++) {
		if (!fbquery(&info)) return(1);

		w = info.width;
		h = info.height;

		if (info.format != GFX_FBFMT_XRGB8888) return(1);

		for (y = 0; y < h; y++) {
			row = y * info.pitch;
			for (x = 0; x < w; x++) {
				c = (((x + t) & 255) << 16) | ((y & 255) << 8) | 128;
				if (x == 0 || y == 0 || x == w - 1 || y == h - 1) c = 0xFFFFFF;
				fb[row + x] = c;
			}
		}

		if (!fbwrite(fb)) return(1);

		frames++;

		if (fps) {
			printf("%d FPS\n", fps);
			fps = 0;
		}
	}

	return(0);
}
