#ifndef tenuis_h_
#define tenuis_h_

/* the public API */

#include <stddef.h>

#define TENUIS_ERRCODE_NOERR 0
#define TENUIS_ERRCODE_INVALUSE 1
#define TENUIS_ERRCODE_INTERNAL 2

struct vm;
struct vfs;
struct file;
typedef struct vm tenuis;

typedef void (*tenuis_interrupt)(struct vm *);
typedef const char *(*tenuis_vfsresolver)(struct vfs *, struct file *);

/* NULL if out of memory; release with tenuis_free */
tenuis *tenuis_new (void);
void tenuis_free (tenuis *vm);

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

/* what the program handed back. owned by the VM: the pointers stay valid
 * until the next tenuis_start or tenuis_destroy */
typedef struct tenuis_results tenuis_results;
const tenuis_results *tenuis_getresults (const tenuis *vm);
size_t tenuis_results_count (const tenuis_results *r);
/* NULL when i is out of range; len may be NULL */
const void *tenuis_results_get (const tenuis_results *r, size_t i, size_t *len);

/* easy-init helpers */
int tenuis_vfsadd_default (tenuis *vm);
int tenuis_vfsrestrict_default (tenuis *vm);
int tenuis_intadd_default (tenuis *vm);

#endif
