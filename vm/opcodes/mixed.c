#include "vm.h"
#include "../locks.c"
#include "../arith.c"

/* the remaining operand orders: source sources are l (literal), r (register)
 * or h (memory), and the destination is r or h. divzero() is in div.c and
 * modzero() is in mod.c, so this must be included after both */

#define SRC_l(x) (x)
#define SRC_r(x) rload(vm, (x))
#define SRC_h(x) hload(vm, (x))

#define NOCHECK(b)
#define DIVCHECK(b) if ((b) == 0) { divzero(vm); return; }
#define MODCHECK(b) if ((b) == 0) { modzero(vm); return; }

#define BINOP(name, A, B, D, LOCK, UNLOCK, STORE, CHECK, EXPR) \
static inline __attribute__((always_inline)) void opcode_##name (struct vm *vm) { \
	LOCK(vm); \
	word x = hload(vm, ++vm->pc); \
	word y = hload(vm, ++vm->pc); \
	word dst = hload(vm, ++vm->pc); \
	word a = SRC_##A(x); \
	word b = SRC_##B(y); \
	CHECK(b) \
	STORE(vm, dst, (EXPR)); \
	UNLOCK(vm); \
}

#define TO_r(name, A, B, CHECK, EXPR) \
	BINOP(name, A, B, r, rlockmem, frlockmem, rstore, CHECK, EXPR)
#define TO_h(name, A, B, CHECK, EXPR) \
	BINOP(name, A, B, h, wlockmem, fwlockmem, hstore, CHECK, EXPR)

#define FAMILY(op, CHECK, EXPR) \
	TO_r(op##rlr, r, l, CHECK, EXPR) \
	TO_h(op##rlh, r, l, CHECK, EXPR) \
	TO_r(op##rhr, r, h, CHECK, EXPR) \
	TO_h(op##rhh, r, h, CHECK, EXPR) \
	TO_r(op##hlr, h, l, CHECK, EXPR) \
	TO_h(op##hlh, h, l, CHECK, EXPR) \
	TO_r(op##hrr, h, r, CHECK, EXPR) \
	TO_h(op##hrh, h, r, CHECK, EXPR)

TO_r(addrlr, r, l, NOCHECK, a + b)
TO_h(addrlh, r, l, NOCHECK, a + b)
TO_r(addrhr, r, h, NOCHECK, a + b)
TO_h(addrhh, r, h, NOCHECK, a + b)
TO_r(addhlr, h, l, NOCHECK, a + b)
TO_h(addhlh, h, l, NOCHECK, a + b)
TO_h(addhrh, h, r, NOCHECK, a + b)
FAMILY(sub, NOCHECK, a - b)
FAMILY(mul, NOCHECK, a * b)
FAMILY(div, DIVCHECK, sdivw(a, b))
FAMILY(udiv, DIVCHECK, udivw(a, b))
FAMILY(mod, MODCHECK, smodw(a, b))
FAMILY(umod, MODCHECK, umodw(a, b))
FAMILY(and, NOCHECK, a & b)
FAMILY(or, NOCHECK, a | b)
FAMILY(xor, NOCHECK, a ^ b)
FAMILY(lshift, NOCHECK, lshiftw(a, b))
FAMILY(rshift, NOCHECK, rshiftw(a, b))
FAMILY(arshift, NOCHECK, arshiftw(a, b))
