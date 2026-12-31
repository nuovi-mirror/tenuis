#include "vm.h"
#include "../locks.c"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#define SDL_MAIN_HANDLED
#include <SDL.h>

#define GFX_MINW 64
#define GFX_MINH 64
#define GFX_MAXW 3840
#define GFX_MAXH 2160
#define GFX_XRGB8888 1

static SDL_Window *win;
static SDL_Renderer *ren;
static SDL_Texture *tex;
static uint32_t *pixels;		/* host copy of the guest buffer */
static int bufw, bufh;			/* as last reported by int 15 */
static int state;			/* 0 = not tried, 1 = open, -1 = failed */
static pthread_t owner;			/* SDL stays on the thread that opened it */

/* typed bytes: filled by whoever polls SDL, drained by interrupt 4 */
static pthread_mutex_t klock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t kcond = PTHREAD_COND_INITIALIZER;
static unsigned char kbuf[256];
static unsigned khead, ktail;

static void kpush (unsigned char c) {
	pthread_mutex_lock(&klock);
	if (khead - ktail < sizeof kbuf) kbuf[khead++ % sizeof kbuf] = c;	/* drop if full */
	pthread_cond_signal(&kcond);
	pthread_mutex_unlock(&klock);
}

static int clamp (int v, int lo, int hi) {
	return v < lo ? lo : v > hi ? hi : v;
}

static int gfx_open (void) {
	const char *env = getenv("TENUIS_GFX_SIZE");
	int w = 720, h = 576;

	if (state) return state == 1 && pthread_equal(owner, pthread_self());
	state = -1;
	owner = pthread_self();
	if (env && sscanf(env, "%dx%d", &w, &h) != 2) w = 320, h = 200;
	w = clamp(w, GFX_MINW, GFX_MAXW);
	h = clamp(h, GFX_MINH, GFX_MAXH);

	SDL_SetMainReady();
	SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");	/* keep ctrl-c */
	if (SDL_Init(SDL_INIT_VIDEO) != 0) goto fail;
	atexit(SDL_Quit);
	win = SDL_CreateWindow("tenuis", SDL_WINDOWPOS_UNDEFINED,
			SDL_WINDOWPOS_UNDEFINED, w, h, SDL_WINDOW_RESIZABLE);
	if (!win) goto fail;
	SDL_SetWindowMinimumSize(win, GFX_MINW, GFX_MINH);
	SDL_SetWindowMaximumSize(win, GFX_MAXW, GFX_MAXH);
	ren = SDL_CreateRenderer(win, -1, 0);
	if (!ren) goto fail;
	bufw = w;
	bufh = h;
	state = 1;
	return 1;
fail:
	fprintf(stderr, "tenuis gfx: %s\n", SDL_GetError());
	return 0;
}

static void gfx_events (void) {
	SDL_Event e;

	while (SDL_PollEvent(&e)) {
		if (e.type == SDL_QUIT) exit(0);
		if (e.type == SDL_TEXTINPUT)
			for (const char *p = e.text.text; *p; p++) kpush((unsigned char)*p);
		if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_RETURN) kpush('\n');
	}
}

/* next byte typed into the window, waiting for one; -1 if there is no window */
int gfx_getc (void) {
	int c;

	if (state != 1) return -1;
	pthread_mutex_lock(&klock);
	while (khead == ktail) {
		if (pthread_equal(owner, pthread_self())) {	/* nobody else will poll */
			pthread_mutex_unlock(&klock);
			SDL_WaitEventTimeout(NULL, 10);
			gfx_events();
			pthread_mutex_lock(&klock);
		} else pthread_cond_wait(&kcond, &klock);
	}
	c = kbuf[ktail++ % sizeof kbuf];
	pthread_mutex_unlock(&klock);
	return c;
}

void int_gfxinfo (struct vm *vm) {
	int w, h, ok = gfx_open();

	if (ok) {
		gfx_events();
		SDL_GetWindowSize(win, &w, &h);
		/* a maximized window can ignore the limits, so clamp again */
		bufw = clamp(w, GFX_MINW, GFX_MAXW);
		bufh = clamp(h, GFX_MINH, GFX_MAXH);
	}
	rstore(vm, 0, ok ? (word)bufw : 0);
	rstore(vm, 1, ok ? (word)bufh : 0);
	rstore(vm, 2, ok ? (word)bufw : 0);
	rstore(vm, 3, ok ? GFX_XRGB8888 : 0);
	rstore(vm, 4, ok ? GFX_MAXW : 0);
	rstore(vm, 5, ok ? GFX_MAXH : 0);
}

void int_gfxpresent (struct vm *vm) {
	static int texw, texh;
	word base = rload(vm, 0);

	if (!gfx_open()) {
		rstore(vm, 0, 1);
		return;
	}
	gfx_events();

	if (!tex || texw != bufw || texh != bufh) {
		uint32_t *p = realloc(pixels, (size_t)bufw * (size_t)bufh * 4);

		if (!p) goto fail;
		pixels = p;
		if (tex) SDL_DestroyTexture(tex);
		tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGB888,	/* XRGB8888 */
				SDL_TEXTUREACCESS_STREAMING, bufw, bufh);
		if (!tex) goto fail;
		texw = bufw;
		texh = bufh;
	}

	/* hload checks bounds and permissions, and faults like any other access */
	rlockmem(vm);
	for (word i = 0; i < (word)(bufw * bufh); i++)
		pixels[i] = hload(vm, base + i);
	frlockmem(vm);

	if (SDL_UpdateTexture(tex, NULL, pixels, bufw * 4) != 0) goto fail;
	SDL_RenderClear(ren);
	SDL_RenderCopy(ren, tex, NULL, NULL);
	SDL_RenderPresent(ren);

	/* for testing without a screen: save what was drawn */
	if (getenv("TENUIS_GFX_DUMP")) {
		FILE *f = fopen(getenv("TENUIS_GFX_DUMP"), "wb");

		if (f) {
			fprintf(f, "P6\n%d %d\n255\n", bufw, bufh);
			for (int i = 0; i < bufw * bufh; i++) {
				fputc(pixels[i] >> 16 & 255, f);
				fputc(pixels[i] >> 8 & 255, f);
				fputc(pixels[i] & 255, f);
			}
			fclose(f);
		}
	}
	rstore(vm, 0, 0);
	return;
fail:
	fprintf(stderr, "tenuis gfx: %s\n", SDL_GetError());
	rstore(vm, 0, 1);
}
