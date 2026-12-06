#ifndef __libt_vfs_h_
#define __libt_vfs_h_

#define VFSERRGENERIC 1
#define VFSERRINVALPATH 2
#define VFSERRRESTRICTED 3
#define VFSERRINTERNAL 4
#define VFSERRUSAGE 5
#define VFSERRFLAGS 6
#define VFSERRCLOSE 7

#define VFSFLAGS_R 0x80000000
#define VFSFLAGS_W 0x40000000
#define VFSFLAGS_RW 0xC0000000

word, word rvfsopen (const byte *path, word pathlen, word flags);
word, word rvfsread (word vfd, byte *buff, word lenhi, word lenlo, word offsethi, word offsetlo);
word, word rvfswrite (word vfd, const byte *buff, word lenhi, word lenlo, word offsethi, word offsetlo);
word rvfsclose (word vfd);

bool, word vfsopen (const byte *path, word flags);
bool, word vfsread (word vfd, byte *buff, word bytes, word offset);
bool, word vfswrite (word vfd, byte *buff, word bytes, word offset);
bool, word vfsclose (word vfd);

#include <vfs/vfsopen.c>
#include <vfs/vfsread.c>
#include <vfs/vfswrite.c>
#include <vfs/vfsclose.c>

#endif
