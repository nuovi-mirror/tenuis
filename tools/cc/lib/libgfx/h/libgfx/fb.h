#ifndef __libgfx_fb_h_
#define __libgfx_fb_h_

#define GFX_FBFMT_XRGB8888 1

/* reasonable max window info */
#define GFX_FBMAXW 3840
#define GFX_FBMAXH 2160

struct fbinfo {
	word width;
	word height;
	word pitch;
	word format;
	word maxw;
	word maxh;
};

bool fbquery (struct fbinfo *info);
bool fbwrite (word *data);

#include <fb/fb.c>

#endif
