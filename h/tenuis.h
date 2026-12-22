#ifndef tenuis_h_
#define tenuis_h_

/* the public API */

#include "vm.h"

#define TENUIS_ERRCODE_NOERR 0
#define TENUIS_ERRCODE_INVALUSE 1
#define TENUIS_ERRCODE_INTERNAL 2

typedef struct vm tenuis;

typedef interrupt_handler tenuis_interrupt;
typedef vfs_resolver tenuis_vfsresolver;

int tenuis_init (tenuis *vm, const char *program, unsigned long long programsize);
int tenuis_destroy (tenuis *vm);

int tenuis_start (tenuis *vm);

/* argv must stay valid while the VM runs */
int tenuis_setargs (tenuis *vm, int argc, const char *const *argv);

int tenuis_intadd (tenuis *vm, int interrupt, tenuis_interrupt function);
int tenuis_intdel (tenuis *vm, int interrupt);

int tenuis_vfsinit (tenuis *vm);
int tenuis_vfsadd (tenuis *vm, const char *base, tenuis_vfsresolver function);
int tenuis_vfsrestrict (tenuis *vm, const char *base);

/* easy-init helpers */
int tenuis_vfsadd_default (tenuis *vm);
int tenuis_vfsrestrict_default (tenuis *vm);
int tenuis_intadd_default (tenuis *vm);

#endif
