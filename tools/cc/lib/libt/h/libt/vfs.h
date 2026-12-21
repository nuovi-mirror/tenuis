#ifndef __libt_vfs_h_
#define __libt_vfs_h_

#define VFSERRGENERIC 1
#define VFSERRINVALPATH 2
#define VFSERRRESTRICTED 3
#define VFSERRINTERNAL 4
#define VFSERRUSAGE 5
#define VFSERRFLAGS 6
#define VFSERRCLOSE 7

#define VFSFLAGS_R 0x1
#define VFSFLAGS_W 0x2
#define VFSFLAGS_RW 0x3
#define VFSFLAGS_DIR 0x4	/* the path is a directory */
#define VFSFLAGS_CREAT 0x8	/* create the path if it does not exist */
#define VFSFLAGS_ENTER 0x10	/* with DIR: make it the current directory (%curr) */
#define VFSFLAGS_DEL 0x20	/* remove the path when it is opened */
#define VFSFLAGS_ANON 0x100	/* with CREAT: nameless file in %temp, gone on close */

word, word rvfsopen (const byte *path, word pathlen, word flags);
word, word rvfsread (word vfd, byte *buff, word lenhi, word lenlo, word offsethi, word offsetlo);
word, word rvfswrite (word vfd, const byte *buff, word lenhi, word lenlo, word offsethi, word offsetlo);
word rvfsclose (word vfd);

bool, word vfsopen (const byte *path, word flags);
bool, word vfsread (word vfd, byte *buff, dword bytes, dword offset);
bool, word vfswrite (word vfd, byte *buff, dword bytes, dword offset);
bool, word vfsclose (word vfd);

#include <vfs/vfsopen.c>
#include <vfs/vfsread.c>
#include <vfs/vfswrite.c>
#include <vfs/vfsclose.c>

#endif
