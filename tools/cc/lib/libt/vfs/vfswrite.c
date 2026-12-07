#include <libt/vfs.h>

bool, word vfswrite (word vfd, byte *buff, dword bytes, dword offset) {
	if (buff == null) return(false, VFSERRUSAGE);
	if (bytes == 0) return(false, VFSERRUSAGE);

	word bhi = (word)(bytes >> 32);
	word blo = (word)bytes;

	word ohi = (word)(offset >> 32);
	word olo = (word)offset;

	word ret, written;
	ret, written = rvfswrite(vfd, buff, bhi, blo, ohi, olo);

	if (ret == 0) return(true, written);
	else return(false, ret);
}
