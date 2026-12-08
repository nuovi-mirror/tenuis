#include <libt/vfs.h>
#include <libt/string.h>

bool, word vfsopen (const byte *path, word flags) {
	if (path == null) return(false, VFSERRINVALPATH);

	word vfd, ret;
	word plen = lenofstr(path);

	ret, vfd = rvfsopen(path, plen, flags);

	if (ret != 0) return(false, ret);
	else return(true, vfd);
}
