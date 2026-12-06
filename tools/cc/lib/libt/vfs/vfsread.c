#include <libt/vfs.h>

bool, word vfsread(word vfd, byte *buff, word bytes, word offset) {
	if (buff == null) return(false, VFSERRUSAGE);
	if (bytes == 0) return(false, VFSERRUSAGE);

	word ret;
	word read;
	ret, read = rvfsread(vfd, buff, 0, bytes, 0, offset);

	if (ret == 0) return(true, read);
	else return(false, ret);
}
