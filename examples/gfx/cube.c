#include <libgfx/fb.h>
#include <libgfx/draw.h>
#include <libt/stdio.h>
#include <libt/threads.h>
#include <libt/atomics.h>
#include <libt/math.h>
#include <libt/vm.h>
#include <libt/error.h>

#define W 720
#define H 576
#define EYE 5.0
#define FOCAL 650.0

word pixels[W * H];
word tick;
word left, right;	/* key presses, written by the reader only */
struct thread_args noargs;
word reader_done;

/* XXX prey the compiler does not optimize the writes away
   I doubt it would since the input comes from an interrupt at runtime
   but technically it is allowed to */

void reader (struct thread_args *args) {
	byte c[4];

	while (rioread(c, 1) == 1) {
		if (c[0] == 'a' || c[0] == 'A') atomic_add(&left, 1);
		if (c[0] == 'd' || c[0] == 'D') atomic_add(&right, 1);
	}

	thread_exit();
}

/* corner i: bit 0 picks x, bit 1 picks y, bit 2 picks z */
word faces[24] = {
	4, 5, 7, 6,	1, 0, 2, 3,	/* front, back */
	5, 1, 3, 7,	0, 4, 6, 2,	/* right, left */
	6, 7, 3, 2,	0, 1, 5, 4	/* top, bottom */
};
word colors[6] = {0xE04040, 0x40C060, 0x4070E0, 0xE0C040, 0xC050C0, 0x40C0C0};

void on_tick (struct timer_info *info, byte *arg) {
	tick = 1;
	timer_init(16, on_tick, null);
}

void draw_cube (struct surface *s, double turn) {
	signed word px[8], py[8];
	double cy = fpcosine(turn), sy = fpsine(turn);
	double cp = fpcosine(PI / 7.0), sp = fpsine(PI / 7.0);	/* fixed tilt */
	double x, y, z, t;
	signed word area;
	word i, f, a, b, c, d;

	for (i = 0; i < 8; i++) {
		x = (i & 1) ? 1.0 : -1.0;
		y = (i & 2) ? 1.0 : -1.0;
		z = (i & 4) ? 1.0 : -1.0;
		t = z * cy - x * sy;		/* turn about y */
		x = x * cy + z * sy;
		z = y * sp + t * cp;		/* tilt about x */
		y = y * cp - t * sp;
		px[i] = (signed word)((double)(W / 2) + FOCAL * x / (EYE - z));
		py[i] = (signed word)((double)(H / 2) - FOCAL * y / (EYE - z));
	}

	/* a cube is convex: skipping back faces is all the sorting needed */
	for (f = 0; f < 6; f++) {
		a = faces[f * 4];
		b = faces[f * 4 + 1];
		c = faces[f * 4 + 2];
		d = faces[f * 4 + 3];
		area = (px[b] - px[a]) * (py[c] - py[a]) - (py[b] - py[a]) * (px[c] - px[a]);
		if (area >= 0) continue;	/* screen y points down */
		dr_fill_triangle(s, px[a], py[a], px[b], py[b], px[c], py[c], colors[f]);
		dr_fill_triangle(s, px[a], py[a], px[c], py[c], px[d], py[d], colors[f]);
	}
}

word main (void) {
	struct fbinfo info;
	struct surface s;
	double turn = 0.6, target;

	s.pix = pixels;
	s.w = W;
	s.h = H;
	timer_init(16, on_tick, null);

	/* open the window first, so the reader reads from it */
	declare(fbquery(&info), "framebuffer query failed");
	declare(thread_spawn(reader, &noargs, &reader_done, 1), "reader thread spawning failed");
	declare(info.format == GFX_FBFMT_XRGB8888, "set your framebuffer format to XRGB8888");

	for (;;) {
		declare(fbquery(&info), "framebuffer query failed");
		declare(info.width == W && info.height == H, "set your framebuffer to 720x576");

		/* ease towards the target, which smooths over key repeat */
		target = 0.6 + 0.12 * ((double)atomic_load(&right) - (double)atomic_load(&left));
		turn = turn + (target - turn) * 0.2;

		dr_clear(&s, 0x101828);
		draw_cube(&s, turn);

		declare(fbwrite(pixels), "framebuffer write failed");

		while (!tick);
		tick = 0;
	}

	return(0);
}
