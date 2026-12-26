#include <stdio.h>
#include <libt/memory.h>

void gfx_info (word *out);
word gfx_present (word *buff);
void fps_start (void);

#define MAXW 800
#define MAXH 800
#define MAXV 1200
#define MAXF 800
#define BUCKETS 1024
#define PI 3.14159265358979
#define EYE 40.0

word fb[MAXW * MAXH];
word frames, fps;		/* used by fps.asm */

/* model: vertices, and faces of four vertices with one normal */
double vx[MAXV], vy[MAXV], vz[MAXV];
double nx[MAXF], ny[MAXF], nz[MAXF];
word corner[MAXF * 4], gearof[MAXF];
word nv, nf;

/* per frame: projected vertices, and faces chained by depth */
double sx[MAXV], sy[MAXV], depth[MAXV];
word color[MAXF], next[MAXF], bucket[BUCKETS];

double gx[3], gy[3];		/* gear centres */
word first[4];			/* first vertex of each gear */

double sine (double a) {
	double term, sum, a2;
	word i;

	while (a > PI) a = a - 2.0 * PI;
	while (a < -PI) a = a + 2.0 * PI;
	term = a;
	sum = a;
	a2 = a * a;
	for (i = 1; i < 9; i++) {
		term = -term * a2 / (double)(2 * i * (2 * i + 1));
		sum = sum + term;
	}
	return sum;
}

double cosine (double a) { return sine(a + PI / 2.0); }

word vertex (double r, double a, double z) {
	vx[nv] = r * cosine(a);
	vy[nv] = r * sine(a);
	vz[nv] = z;
	return nv++;
}

/* corners go counterclockwise as seen from outside */
void face (word gear, word a, word b, word c, word d, double x, double y, double z) {
	corner[nf * 4] = a;
	corner[nf * 4 + 1] = b;
	corner[nf * 4 + 2] = c;
	corner[nf * 4 + 3] = d;
	nx[nf] = x;
	ny[nf] = y;
	nz[nf] = z;
	gearof[nf] = gear;
	nf++;
}

/* the normal of a side wall running from vertex a to vertex b */
void wall (word gear, word a, word b, word bback, word aback) {
	double dx = vx[b] - vx[a], dy = vy[b] - vy[a];
	double len = dx * dx + dy * dy, l = 1.0;
	word i;

	for (i = 0; i < 20; i++) l = (l + len / l) / 2.0;	/* square root */
	face(gear, a, aback, bback, b, dy / l, -dx / l, 0.0);
}

void gear (word g, double hole, double outer, double width, word teeth) {
	double step = 2.0 * PI / (double)teeth, q = step / 4.0;
	double root = outer - 0.35, tip = outer + 0.35, a, h = width / 2.0;
	double rad[5], ang[5];
	word t, s, k, p[10], in[6];	/* [vertex * 2 + side] */

	first[g] = nv;
	for (t = 0; t < teeth; t++) {
		a = (double)t * step;
		rad[0] = root; rad[1] = tip; rad[2] = tip; rad[3] = root; rad[4] = root;
		for (k = 0; k < 5; k++) ang[k] = a + (double)k * q;
		for (s = 0; s < 2; s++) {
			double z = s ? -h : h;

			for (k = 0; k < 5; k++) p[k * 2 + s] = vertex(rad[k], ang[k], z);
			in[0 * 2 + s] = vertex(hole, ang[0], z);
			in[1 * 2 + s] = vertex(hole, ang[3], z);
			in[2 * 2 + s] = vertex(hole, ang[4], z);
		}
		/* front, then back */
		face(g, in[0 * 2 + 0], p[0 * 2 + 0], p[3 * 2 + 0], in[1 * 2 + 0], 0.0, 0.0, 1.0);
		face(g, in[1 * 2 + 0], p[3 * 2 + 0], p[4 * 2 + 0], in[2 * 2 + 0], 0.0, 0.0, 1.0);
		face(g, p[0 * 2 + 0], p[1 * 2 + 0], p[2 * 2 + 0], p[3 * 2 + 0], 0.0, 0.0, 1.0);
		face(g, in[1 * 2 + 1], p[3 * 2 + 1], p[0 * 2 + 1], in[0 * 2 + 1], 0.0, 0.0, -1.0);
		face(g, in[2 * 2 + 1], p[4 * 2 + 1], p[3 * 2 + 1], in[1 * 2 + 1], 0.0, 0.0, -1.0);
		face(g, p[3 * 2 + 1], p[2 * 2 + 1], p[1 * 2 + 1], p[0 * 2 + 1], 0.0, 0.0, -1.0);
		for (k = 0; k < 4; k++)		/* the toothed rim */
			wall(g, p[k * 2 + 0], p[(k + 1) * 2 + 0], p[(k + 1) * 2 + 1], p[k * 2 + 1]);
		/* the hole faces inwards */
		wall(g, in[1 * 2 + 0], in[0 * 2 + 0], in[0 * 2 + 1], in[1 * 2 + 1]);
		wall(g, in[2 * 2 + 0], in[1 * 2 + 0], in[1 * 2 + 1], in[2 * 2 + 1]);
	}
	first[g + 1] = nv;
}

/* fill a convex quad; all coordinates are on screen */
void quad (word f, word w, word h) {
	double x[4], y[4], top, bottom, left, right, yc, xc;
	word i, j, row, xl, xr;

	for (i = 0; i < 4; i++) {
		x[i] = sx[corner[f * 4 + i]];
		y[i] = sy[corner[f * 4 + i]];
	}
	top = y[0];
	bottom = y[0];
	for (i = 1; i < 4; i++) {
		if (y[i] < top) top = y[i];
		if (y[i] > bottom) bottom = y[i];
	}
	for (row = (word)(top + 0.5); row < (word)(bottom + 0.5) && row < h; row++) {
		yc = (double)row + 0.5;
		left = 100000.0;
		right = 0.0;
		for (i = 0; i < 4; i++) {
			j = (i + 1) & 3;
			if ((y[i] <= yc && y[j] > yc) || (y[j] <= yc && y[i] > yc)) {
				xc = x[i] + (yc - y[i]) * (x[j] - x[i]) / (y[j] - y[i]);
				if (xc < left) left = xc;
				if (xc > right) right = xc;
			}
		}
		if (left > right) continue;
		xl = (word)(left + 0.5);
		xr = (word)(right + 0.5);
		if (xr > w) xr = w;
		if (xr > xl) setmem(&fb[row * w + xl], color[f], xr - xl);
	}
}

void draw_scene (word w, word h, double turn) {
	/* the view: 30 degrees about y, then 20 about x, as glxgears has it */
	double cy = cosine(PI / 6.0), syaw = sine(PI / 6.0);
	double cp = cosine(PI / 9.0), sp = sine(PI / 9.0);
	double half = (double)(w < h ? w : h) / 2.0;
	double spin[3], c, s, x, y, z, t, lit, area, d;
	word base[3], g, i, f, k, a, b, col, r, gr, bl;

	spin[0] = turn;
	spin[1] = -2.0 * turn - 9.0 * PI / 180.0;
	spin[2] = -2.0 * turn - 25.0 * PI / 180.0;

	for (g = 0; g < 3; g++) {
		c = cosine(spin[g]);
		s = sine(spin[g]);
		for (i = first[g]; i < first[g + 1]; i++) {
			x = vx[i] * c - vy[i] * s + gx[g];
			y = vx[i] * s + vy[i] * c + gy[g];
			z = vz[i];
			t = -x * syaw + z * cy;
			x = x * cy + z * syaw;
			z = y * sp + t * cp;
			y = y * cp - t * sp;
			d = EYE - z;
			sx[i] = (double)w / 2.0 + half * 5.0 * x / d;
			sy[i] = (double)h / 2.0 - half * 5.0 * y / d;
			depth[i] = d;
		}
	}

	setmem(fb, 0, w * h);
	for (i = 0; i < BUCKETS; i++) bucket[i] = 0;

	for (f = 0; f < nf; f++) {
		/* facing away? (screen y points down) */
		area = 0.0;
		d = 0.0;
		for (k = 0; k < 4; k++) {
			a = corner[f * 4 + k];
			b = corner[f * 4 + ((k + 1) & 3)];
			area = area + sx[a] * sy[b] - sx[b] * sy[a];
			d = d + depth[a];
		}
		if (area >= 0.0) continue;

		g = gearof[f];
		c = cosine(spin[g]);
		s = sine(spin[g]);
		x = nx[f] * c - ny[f] * s;
		y = nx[f] * s + ny[f] * c;
		z = nz[f];
		t = -x * syaw + z * cy;
		x = x * cy + z * syaw;
		z = y * sp + t * cp;
		y = y * cp - t * sp;
		lit = (x + y + 2.0 * z) / 2.449;	/* light from (1,1,2) */
		if (lit < 0.0) lit = 0.0;
		lit = 0.25 + 0.75 * lit;

		col = g == 0 ? 0xCC1A00 : g == 1 ? 0x00CC33 : 0x3333FF;
		r = (word)((double)(col >> 16) * lit);
		gr = (word)((double)((col >> 8) & 255) * lit);
		bl = (word)((double)(col & 255) * lit);
		color[f] = (r << 16) | (gr << 8) | bl;

		/* d is four depths, all between 25 and 55 */
		k = (word)((d / 4.0 - 25.0) * (double)BUCKETS / 30.0);
		if (k >= BUCKETS) k = BUCKETS - 1;
		next[f] = bucket[k];
		bucket[k] = f + 1;
	}

	/* farthest first */
	for (i = BUCKETS; i > 0; i--)
		for (f = bucket[i - 1]; f; f = next[f - 1])
			quad(f - 1, w, h);
}

word main (void) {
	word info[4];
	double turn = 0.0;

	gx[0] = -3.0; gy[0] = -2.0;
	gx[1] = 3.1;  gy[1] = -2.0;
	gx[2] = -3.1; gy[2] = 4.2;
	gear(0, 1.0, 4.0, 1.0, 20);
	gear(1, 0.5, 2.0, 2.0, 10);
	gear(2, 1.3, 2.0, 0.5, 10);

	fps_start();
	for (;;) {
		gfx_info(info);
		if (info[3] != 1 || info[0] > MAXW || info[1] > MAXH) {
			printf("no usable display (at most %dx%d)\n", MAXW, MAXH);
			return 1;
		}
		draw_scene(info[0], info[1], turn);
		if (gfx_present(fb)) return 1;
		turn = turn + 0.03;
		if (turn > 2.0 * PI) turn = turn - 2.0 * PI;
		frames++;
		if (fps) {
			printf("%d FPS\n", fps);
			fps = 0;
		}
	}
	return 0;
}
