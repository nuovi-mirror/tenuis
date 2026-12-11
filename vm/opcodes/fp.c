#include "vm.h"
#include "../locks.c"
#include "../arith.c"
#include "../fparith.c"

/* operand fetch; the memory lock must be held */
static inline __attribute__((always_inline)) word fpfetchr (struct vm *vm) {
	return hload(vm, ++vm->pc);
}

static inline __attribute__((always_inline)) dword fpfetchl (struct vm *vm) {
	word hi = hload(vm, ++vm->pc);
	word lo = hload(vm, ++vm->pc);
	return ((dword)hi << 32) | lo;
}

/* the four operand forms of a binary operation */
#define FP_DDD(NAME, OP) \
static inline __attribute__((always_inline)) void opcode_fp##NAME##ddd (struct vm *vm) { \
	rlockmem(vm); \
	word r0 = fpfetchr(vm); \
	word r1 = fpfetchr(vm); \
	word dst = fpfetchr(vm); \
	frlockmem(vm); \
	dword a = dload(vm, r0); \
	dword b = dload(vm, r1); \
	dstore(vm, dst, OP(a, b)); \
}

#define FP_LDD(NAME, OP) \
static inline __attribute__((always_inline)) void opcode_fp##NAME##ldd (struct vm *vm) { \
	rlockmem(vm); \
	dword a = fpfetchl(vm); \
	word r1 = fpfetchr(vm); \
	word dst = fpfetchr(vm); \
	frlockmem(vm); \
	dword b = dload(vm, r1); \
	dstore(vm, dst, OP(a, b)); \
}

#define FP_DLD(NAME, OP) \
static inline __attribute__((always_inline)) void opcode_fp##NAME##dld (struct vm *vm) { \
	rlockmem(vm); \
	word r0 = fpfetchr(vm); \
	dword b = fpfetchl(vm); \
	word dst = fpfetchr(vm); \
	frlockmem(vm); \
	dword a = dload(vm, r0); \
	dstore(vm, dst, OP(a, b)); \
}

#define FP_LLD(NAME, OP) \
static inline __attribute__((always_inline)) void opcode_fp##NAME##lld (struct vm *vm) { \
	rlockmem(vm); \
	dword a = fpfetchl(vm); \
	dword b = fpfetchl(vm); \
	word dst = fpfetchr(vm); \
	frlockmem(vm); \
	dstore(vm, dst, OP(a, b)); \
}

#define FP_ORDERED(NAME, OP) \
	FP_DDD(NAME, OP) FP_LDD(NAME, OP) FP_DLD(NAME, OP) FP_LLD(NAME, OP)

/* addition and multiplication give the same result whichever way round, so
 * a literal needs no second form */
#define FP_COMMUTATIVE(NAME, OP) \
	FP_DDD(NAME, OP) FP_LDD(NAME, OP) FP_LLD(NAME, OP)

FP_COMMUTATIVE(add, fpop_add)
FP_ORDERED(sub, fpop_sub)
FP_COMMUTATIVE(mul, fpop_mul)
FP_ORDERED(div, fpop_div)
FP_ORDERED(mod, fpop_mod)

/* sqrt(double reg) -> double reg */
static inline __attribute__((always_inline)) void opcode_fpsqrtdd (struct vm *vm) {
	rlockmem(vm);
	word r0 = fpfetchr(vm);
	word dst = fpfetchr(vm);
	frlockmem(vm);
	dstore(vm, dst, fpop_sqrt(dload(vm, r0)));
}

/* sqrt(inline) -> double reg */
static inline __attribute__((always_inline)) void opcode_fpsqrtld (struct vm *vm) {
	rlockmem(vm);
	dword a = fpfetchl(vm);
	word dst = fpfetchr(vm);
	frlockmem(vm);
	dstore(vm, dst, fpop_sqrt(a));
}

/* cmp(double reg, double reg) -> reg */
static inline __attribute__((always_inline)) void opcode_fpcmpddr (struct vm *vm) {
	rlockmem(vm);
	word r0 = fpfetchr(vm);
	word r1 = fpfetchr(vm);
	word rd = fpfetchr(vm);
	frlockmem(vm);
	word res;
	fpcmp(dload(vm, r0), dload(vm, r1), &res);
	rstore(vm, rd, res);
}

/* cmp(inline, double reg) -> reg */
static inline __attribute__((always_inline)) void opcode_fpcmpldr (struct vm *vm) {
	rlockmem(vm);
	dword a = fpfetchl(vm);
	word r1 = fpfetchr(vm);
	word rd = fpfetchr(vm);
	frlockmem(vm);
	word res;
	fpcmp(a, dload(vm, r1), &res);
	rstore(vm, rd, res);
}

/* cmp(double reg, inline) -> reg */
static inline __attribute__((always_inline)) void opcode_fpcmpdlr (struct vm *vm) {
	rlockmem(vm);
	word r0 = fpfetchr(vm);
	dword b = fpfetchl(vm);
	word rd = fpfetchr(vm);
	frlockmem(vm);
	word res;
	fpcmp(dload(vm, r0), b, &res);
	rstore(vm, rd, res);
}

/* double reg -> double reg, converting between integer and double */
#define FP_CVT_DD(NAME, FN) \
static inline __attribute__((always_inline)) void opcode_fp##NAME##dd (struct vm *vm) { \
	rlockmem(vm); \
	word r0 = fpfetchr(vm); \
	word dst = fpfetchr(vm); \
	frlockmem(vm); \
	dstore(vm, dst, FN(dload(vm, r0))); \
}

FP_CVT_DD(itof, fpcv_itof)	/* signed 64-bit integer -> double */
FP_CVT_DD(uitof, fpcv_uitof)	/* unsigned 64-bit integer -> double */
FP_CVT_DD(ftoi, fpcv_ftoi)	/* double -> signed 64-bit integer */
FP_CVT_DD(ftoui, fpcv_ftoui)	/* double -> unsigned 64-bit integer */

/* signed word register -> double register */
static inline __attribute__((always_inline)) void opcode_fpitofrd (struct vm *vm) {
	rlockmem(vm);
	word r0 = fpfetchr(vm);
	word dst = fpfetchr(vm);
	frlockmem(vm);
	dstore(vm, dst, fpcv_itof(sextw(rload(vm, r0))));
}

/* double register -> signed word register */
static inline __attribute__((always_inline)) void opcode_fpftoidr (struct vm *vm) {
	rlockmem(vm);
	word r0 = fpfetchr(vm);
	word dst = fpfetchr(vm);
	frlockmem(vm);
	rstore(vm, dst, fpcv_ftow(dload(vm, r0)));
}
