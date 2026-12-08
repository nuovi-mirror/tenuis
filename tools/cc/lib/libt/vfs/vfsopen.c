#include <libt/vfs.h>
#include <libt/string.h>

bool, word vfsopen (const byte *path, word flags) {
	if (path == null) return(false, VFSERRINVALPATH);

	word vfd, ret;
	word plen = lenofstr(path);
	word bsize = len + sizeof("%real");
	byte buff[bsize];
	copystr("%real", buff);
	appendstr(buff, path);

	ret, vfd = rvfsopen(buff, plen, flags);

	if (ret != 0) return(false, ret);
	else return(true, vfd);
}
