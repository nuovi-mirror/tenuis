#include <libgfx/fb.h>

word fb[1024 * 768];

word main (void) {
	word i;
	struct fbinfo info;

	for (;;) {
		if (!fbquery(&info)) return(1);
		if (info.format != GFX_FBFMT_XRGB8888) return(1);
		for (i = 0; i < info.width * info.height; i++)
			fb[i] = 0xFF0000;
		if (!fbwrite(fb)) return(1);
	}
}
