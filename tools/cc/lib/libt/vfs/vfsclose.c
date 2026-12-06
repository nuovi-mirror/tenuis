#include <libt/vfs.h>

bool, word vfsclose (word vfd) {
	word r = rvfsclose(vfd);
	if (r == 0) return(true, 0);
	else return(false, r);
}
