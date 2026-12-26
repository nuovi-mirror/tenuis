#include "vm.h"
#include "../locks.c"

/* loads are (base, index, dst, k) and stores (src, base, index, k) */
#define PBODY(name, ACCESS, K, OP, LOCK, UNLOCK, DATA, BASE, INDEX) \
static inline __attribute__((always_inline)) void opcode_##name (struct vm *vm) { \
	LOCK(vm); \
	word x = hload(vm, ++vm->pc); \
	word y = hload(vm, ++vm->pc); \
	word z = hload(vm, ++vm->pc); \
	word k = hload(vm, ++vm->pc); \
	word step = K_##K(k); \
	word addr = rload(vm, BASE) + (rload(vm, INDEX) OP step); \
	ACCESS(vm, addr, DATA); \
	UNLOCK(vm); \
}

#define PLOADS(name, ACCESS, K, OP) \
	PBODY(name, ACCESS, K, OP, rlockmem, frlockmem, z, x, y)
#define PSTORES(name, ACCESS, K, OP) \
	PBODY(name, ACCESS, K, OP, wlockmem, fwlockmem, x, y, z)

PLOADS(loadaddxrrrl, XLOAD, l, +)
PLOADS(loadaddxrrrr, XLOAD, r, +)
PLOADS(loadmulxrrrl, XLOAD, l, *)
PLOADS(loadmulxrrrr, XLOAD, r, *)
PSTORES(storeaddxrrrl, XSTORE, l, +)
PSTORES(storeaddxrrrr, XSTORE, r, +)
PSTORES(storemulxrrrl, XSTORE, l, *)
PSTORES(storemulxrrrr, XSTORE, r, *)
PLOADS(bloadaddxrrrl, XBLOAD, l, +)
PLOADS(bloadaddxrrrr, XBLOAD, r, +)
PLOADS(bloadmulxrrrl, XBLOAD, l, *)
PLOADS(bloadmulxrrrr, XBLOAD, r, *)
PSTORES(bstoreaddxrrrl, XBSTORE, l, +)
PSTORES(bstoreaddxrrrr, XBSTORE, r, +)
PSTORES(bstoremulxrrrl, XBSTORE, l, *)
PSTORES(bstoremulxrrrr, XBSTORE, r, *)
PLOADS(dwloadaddxrrdl, XDWLOAD, l, +)
PLOADS(dwloadaddxrrdr, XDWLOAD, r, +)
PLOADS(dwloadmulxrrdl, XDWLOAD, l, *)
PLOADS(dwloadmulxrrdr, XDWLOAD, r, *)
PSTORES(dwstoreaddxdrrl, XDWSTORE, l, +)
PSTORES(dwstoreaddxdrrr, XDWSTORE, r, +)
PSTORES(dwstoremulxdrrl, XDWSTORE, l, *)
PSTORES(dwstoremulxdrrr, XDWSTORE, r, *)
