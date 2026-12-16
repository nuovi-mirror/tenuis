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

/* others */
#define EINVAL 5
#define EBADF 6
#define ENOENT 7
#define EIO 8
#define ENOMEM 9

#endif
