#ifndef __libgfx_fb_h_
#define __libgfx_fb_h_

#define GFX_FBFMT_XRGB8888 1

struct fbinfo {
	word width;
	word height;
	word pitch;
	word format;
};

bool fbquery (struct fbinfo *info);
bool fbwrite (word *data);

#include <fb/fb.c>

#endif
