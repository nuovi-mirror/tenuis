#include <libt/vfs.h>

/* r, w, with optional b and +; -1 for anything else (no append yet) */
word fmodetomap (const char *mode) {
	if (mode[0] != 'r' && mode[0] != 'w') return(-1);

	bool plus = false;
	word i = 1;
	while (mode[i] != '\0') {
		if (mode[i] == '+') plus = true;
		else if (mode[i] != 'b') return(-1);
		i++;
	}

	if (plus) return(VFSFLAGS_RW);
	if (mode[0] == 'w') return(VFSFLAGS_W);
	return(VFSFLAGS_R);
}
