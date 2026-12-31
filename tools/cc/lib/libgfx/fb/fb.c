#include <libgfx/raw.h>
#include <libgfx/fb.h>

bool fbquery (struct fbinfo *info) {
	if (info == null) return(false);
	word a[4];

	gfx_info(a);
	if (a[0] == 0) return(false);

	info->width = a[0];
	info->height = a[1];
	info->pitch = a[2];
	info->format = a[3];
	info->maxw = a[4];
	info->maxh = a[5];

	return(true);
}

bool fbwrite (word *data) {
	if (data == null) return(false);
	if (gfx_present(data)) return(false);
	return(true);
}
