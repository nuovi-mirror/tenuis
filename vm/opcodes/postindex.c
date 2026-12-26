#include "vm.h"
#include "../locks.c"

#define XLOAD(vm, addr, reg) rstore(vm, reg, hload(vm, addr))
#define XSTORE(vm, addr, reg) hstore(vm, addr, rload(vm, reg))
#define XBLOAD(vm, addr, reg) \
	rstore(vm, reg, (rload(vm, reg) & 0xFFFFFF00u) | bread(vm, (addr) / 4, (addr) & 3u))
#define XBSTORE(vm, addr, reg) \
	bwrite(vm, (addr) / 4, (addr) & 3u, (byte)(rload(vm, reg) & 0xFFu))
#define XDWLOAD(vm, addr, reg) dstore(vm, reg, hdload(vm, addr))
#define XDWSTORE(vm, addr, reg) hdstore(vm, addr, dload(vm, reg))

#define K_l(x) (x)
#define K_r(x) rload(vm, (x))

/* loads are (base, index, dst, k) and stores (src, base, index, k) */
#define BODY(name, ACCESS, K, OP, LOCK, UNLOCK, A, B, C, DATA, BASE, INDEX) \
static inline __attribute__((always_inline)) void opcode_##name (struct vm *vm) { \
	LOCK(vm); \
	word A = hload(vm, ++vm->pc); \
	word B = hload(vm, ++vm->pc); \
	word C = hload(vm, ++vm->pc); \
	word k = hload(vm, ++vm->pc); \
	word addr = rload(vm, BASE) + rload(vm, INDEX); \
	ACCESS(vm, addr, DATA); \
	word step = K_##K(k); \
	rstore(vm, INDEX, rload(vm, INDEX) OP step); \
	UNLOCK(vm); \
}

#define LOADS(name, ACCESS, K, OP) \
	BODY(name, ACCESS, K, OP, rlockmem, frlockmem, x, y, z, z, x, y)
#define STORES(name, ACCESS, K, OP) \
	BODY(name, ACCESS, K, OP, wlockmem, fwlockmem, x, y, z, x, y, z)

LOADS(loadxaddrrrl, XLOAD, l, +)
LOADS(loadxaddrrrr, XLOAD, r, +)
LOADS(loadxmulrrrl, XLOAD, l, *)
LOADS(loadxmulrrrr, XLOAD, r, *)
STORES(storexaddrrrl, XSTORE, l, +)
STORES(storexaddrrrr, XSTORE, r, +)
STORES(storexmulrrrl, XSTORE, l, *)
STORES(storexmulrrrr, XSTORE, r, *)
LOADS(bloadxaddrrrl, XBLOAD, l, +)
LOADS(bloadxaddrrrr, XBLOAD, r, +)
LOADS(bloadxmulrrrl, XBLOAD, l, *)
LOADS(bloadxmulrrrr, XBLOAD, r, *)
STORES(bstorexaddrrrl, XBSTORE, l, +)
STORES(bstorexaddrrrr, XBSTORE, r, +)
STORES(bstorexmulrrrl, XBSTORE, l, *)
STORES(bstorexmulrrrr, XBSTORE, r, *)
LOADS(dwloadxaddrrdl, XDWLOAD, l, +)
LOADS(dwloadxaddrrdr, XDWLOAD, r, +)
LOADS(dwloadxmulrrdl, XDWLOAD, l, *)
LOADS(dwloadxmulrrdr, XDWLOAD, r, *)
STORES(dwstorexadddrrl, XDWSTORE, l, +)
STORES(dwstorexadddrrr, XDWSTORE, r, +)
STORES(dwstorexmuldrrl, XDWSTORE, l, *)
STORES(dwstorexmuldrrr, XDWSTORE, r, *)
