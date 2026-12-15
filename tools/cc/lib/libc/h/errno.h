#ifndef __libc_errno_h_
#define __libc_errno_h_

/* tenuis-specific error codes */
#define ENOERR 0
#define EINTERNAL 1

global unsigned word errno = ENOERR;

/* C error codes */
#define EDOM 2
#define ERANGE 3
#define EILSEQ 4

/* POSIX error codes */
#define EPERM 5
#define ENOENT 6
#define ESRCH 7
#define EINTR 8
#define EIO 9
#define ENXIO 10
#define E2BIG 11
#define ENOEXEC 12
#define EBADF 13
#define ECHILD 14
#define EAGAIN 15
#define ENOMEM 16
#define EACCES 17
#define EFAULT 18
#define ENOTBLK 19
#define EBUSY 20
#define EEXIST 21
#define EXDEV 22
#define ENOTDIR 23
#define EISDIR 24
#define EINVAL 25
#define ENFILE 26
#define EMFILE 27
#define ENOTTY 28
#define ETXTBSY 29
#define EFBIG 30
#define ENOSPC 31
#define ESPIPE 32
#define EROFS 33
#define EMLINK 34
#define EPIPE 35
#define EDOM 36
#define ERANGE 37

/* XXX finish this */

#endif
