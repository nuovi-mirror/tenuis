#include <libt/vfs.h>
#include <libt/string.h>
#include <stdio.h>

word fmodetomap (const char *mode) {
	word x;

	/* read-only */
	_, x = cmpstr(mode, "r");
	if (x == 5) return(VFSFLAGS_R);

	_, x = cmpstr(mode, "rb");
	if (x == 5) return(VFSFLAGS_R);

	/* read-write */
	_, x = cmpstr(mode, "r+");
	if (x == 5) return(VFSFLAGS_RW);

	_, x = cmpstr(mode, "rb+");
	if (x == 5) return(VFSFLAGS_RW);

	_, x = cmpstr(mode, "r+b");
	if (x == 5) return(VFSFLAGS_RW);

	/* write-only */
	_, x = cmpstr(mode, "w");
	if (x == 5) return(VFSFLAGS_W);

	_, x = cmpstr(mode, "wb");
	if (x == 5) return(VFSFLAGS_W);


	return(VFSFLAGS_R); /* default to read-only */
}
