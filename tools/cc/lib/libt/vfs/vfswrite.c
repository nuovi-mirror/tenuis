#include <libt/vfs.h>

bool, word vfswrite (word vfd, byte *buff, word bytes, word offset) {
	if (buff == null) return(false, VFSERRUSAGE);
	if (bytes == 0) return(false, VFSERRUSAGE);

	word ret, written;
	ret, written = rvfswrite(vfd, buff, 0, bytes, 0, offset);

	if (ret == 0) return(true, written);
	else return(false, ret);
}
