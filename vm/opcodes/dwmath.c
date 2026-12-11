#include "vm.h"
#include "../locks.c"
#include "../arith.c"

/* operand fetch; the memory lock must be held */
static inline __attribute__((always_inline)) word dwfetchr (struct vm *vm) {
	return hload(vm, ++vm->pc);
}

static inline __attribute__((always_inline)) dword dwfetchl (struct vm *vm) {
	word hi = hload(vm, ++vm->pc);
	word lo = hload(vm, ++vm->pc);
	return ((dword)hi << 32) | lo;
}

static inline __attribute__((always_inline)) void dwdivzero (struct vm *vm) {
	vm->error = VMERRFATAL;
	vm->errcode = VMERRCODEDIVZERO;
	vm->errmsg = "Divide by zero!";
	error(vm);
}

static inline __attribute__((always_inline)) void dwmodzero (struct vm *vm) {
	vm->error = VMERRFATAL;
	vm->errcode = VMERRCODEMODZERO;
	vm->errmsg = "Modulo by zero!";
	error(vm);
}

static inline __attribute__((always_inline)) dword dwop_sub (struct vm *vm, dword a, dword b) {
	(void)vm;
	return a - b;
}

static inline __attribute__((always_inline)) dword dwop_mul (struct vm *vm, dword a, dword b) {
	(void)vm;
	return a * b;
}

static inline __attribute__((always_inline)) dword dwop_div (struct vm *vm, dword a, dword b) {
	if (b == 0) { dwdivzero(vm); return 0; }
	return sdivd(a, b);
}

static inline __attribute__((always_inline)) dword dwop_mod (struct vm *vm, dword a, dword b) {
	if (b == 0) { dwmodzero(vm); return 0; }
	return smodd(a, b);
}

static inline __attribute__((always_inline)) dword dwop_udiv (struct vm *vm, dword a, dword b) {
	if (b == 0) { dwdivzero(vm); return 0; }
	return udivd(a, b);
}

static inline __attribute__((always_inline)) dword dwop_umod (struct vm *vm, dword a, dword b) {
	if (b == 0) { dwmodzero(vm); return 0; }
	return umodd(a, b);
}

static inline __attribute__((always_inline)) dword dwop_and (struct vm *vm, dword a, dword b) {
	(void)vm;
	return a & b;
}

static inline __attribute__((always_inline)) dword dwop_or (struct vm *vm, dword a, dword b) {
	(void)vm;
	return a | b;
}

static inline __attribute__((always_inline)) dword dwop_xor (struct vm *vm, dword a, dword b) {
	(void)vm;
	return a ^ b;
}

static inline __attribute__((always_inline)) dword dwop_lshift (struct vm *vm, dword a, dword b) {
	(void)vm;
	return lshiftd(a, b);
}

static inline __attribute__((always_inline)) dword dwop_rshift (struct vm *vm, dword a, dword b) {
	(void)vm;
	return rshiftd(a, b);
}

static inline __attribute__((always_inline)) dword dwop_arshift (struct vm *vm, dword a, dword b) {
	(void)vm;
	return arshiftd(a, b);
}

/* the four operand forms */
#define DW_DDD(NAME, OP) \
static inline __attribute__((always_inline)) void opcode_dw##NAME##ddd (struct vm *vm) { \
	rlockmem(vm); \
	word r0 = dwfetchr(vm); \
	word r1 = dwfetchr(vm); \
	word dst = dwfetchr(vm); \
	frlockmem(vm); \
	dword a = dload(vm, r0); \
	dword b = dload(vm, r1); \
	dstore(vm, dst, OP(vm, a, b)); \
}

#define DW_LDD(NAME, OP) \
static inline __attribute__((always_inline)) void opcode_dw##NAME##ldd (struct vm *vm) { \
	rlockmem(vm); \
	dword a = dwfetchl(vm); \
	word r1 = dwfetchr(vm); \
	word dst = dwfetchr(vm); \
	frlockmem(vm); \
	dword b = dload(vm, r1); \
	dstore(vm, dst, OP(vm, a, b)); \
}

#define DW_DLD(NAME, OP) \
static inline __attribute__((always_inline)) void opcode_dw##NAME##dld (struct vm *vm) { \
	rlockmem(vm); \
	word r0 = dwfetchr(vm); \
	dword b = dwfetchl(vm); \
	word dst = dwfetchr(vm); \
	frlockmem(vm); \
	dword a = dload(vm, r0); \
	dstore(vm, dst, OP(vm, a, b)); \
}

#define DW_LLD(NAME, OP) \
static inline __attribute__((always_inline)) void opcode_dw##NAME##lld (struct vm *vm) { \
	rlockmem(vm); \
	dword a = dwfetchl(vm); \
	dword b = dwfetchl(vm); \
	word dst = dwfetchr(vm); \
	frlockmem(vm); \
	dstore(vm, dst, OP(vm, a, b)); \
}

#define DW_ORDERED(NAME, OP) \
	DW_DDD(NAME, OP) DW_LDD(NAME, OP) DW_DLD(NAME, OP) DW_LLD(NAME, OP)

#define DW_COMMUTATIVE(NAME, OP) \
	DW_DDD(NAME, OP) DW_LDD(NAME, OP) DW_LLD(NAME, OP)

DW_ORDERED(sub, dwop_sub)
DW_COMMUTATIVE(mul, dwop_mul)
DW_ORDERED(div, dwop_div)
DW_ORDERED(mod, dwop_mod)
DW_ORDERED(udiv, dwop_udiv)
DW_ORDERED(umod, dwop_umod)
DW_COMMUTATIVE(and, dwop_and)
DW_COMMUTATIVE(or, dwop_or)
DW_COMMUTATIVE(xor, dwop_xor)
DW_ORDERED(lshift, dwop_lshift)
DW_ORDERED(rshift, dwop_rshift)
DW_ORDERED(arshift, dwop_arshift)

/* double reg -> double reg */
static inline __attribute__((always_inline)) void opcode_dwnotdd (struct vm *vm) {
	rlockmem(vm);
	word r0 = dwfetchr(vm);
	word dst = dwfetchr(vm);
	frlockmem(vm);
	dstore(vm, dst, ~dload(vm, r0));
}

/* inline -> double reg */
static inline __attribute__((always_inline)) void opcode_dwnotld (struct vm *vm) {
	rlockmem(vm);
	dword a = dwfetchl(vm);
	word dst = dwfetchr(vm);
	frlockmem(vm);
	dstore(vm, dst, ~a);
}

/* cmp(double reg, double reg) -> reg */
static inline __attribute__((always_inline)) void opcode_dwcmpddr (struct vm *vm) {
	rlockmem(vm);
	word r0 = dwfetchr(vm);
	word r1 = dwfetchr(vm);
	word rd = dwfetchr(vm);
	frlockmem(vm);
	word res;
	dwordcmp(dload(vm, r0), dload(vm, r1), &res);
	rstore(vm, rd, res);
}

/* cmp(inline, double reg) -> reg */
static inline __attribute__((always_inline)) void opcode_dwcmpldr (struct vm *vm) {
	rlockmem(vm);
	dword a = dwfetchl(vm);
	word r1 = dwfetchr(vm);
	word rd = dwfetchr(vm);
	frlockmem(vm);
	word res;
	dwordcmp(a, dload(vm, r1), &res);
	rstore(vm, rd, res);
}

/* cmp(double reg, inline) -> reg */
static inline __attribute__((always_inline)) void opcode_dwcmpdlr (struct vm *vm) {
	rlockmem(vm);
	word r0 = dwfetchr(vm);
	dword b = dwfetchl(vm);
	word rd = dwfetchr(vm);
	frlockmem(vm);
	word res;
	dwordcmp(dload(vm, r0), b, &res);
	rstore(vm, rd, res);
}

/* unsigned cmp(double reg, double reg) -> reg */
static inline __attribute__((always_inline)) void opcode_dwucmpddr (struct vm *vm) {
	rlockmem(vm);
	word r0 = dwfetchr(vm);
	word r1 = dwfetchr(vm);
	word rd = dwfetchr(vm);
	frlockmem(vm);
	word res;
	udwordcmp(dload(vm, r0), dload(vm, r1), &res);
	rstore(vm, rd, res);
}

/* unsigned cmp(inline, double reg) -> reg */
static inline __attribute__((always_inline)) void opcode_dwucmpldr (struct vm *vm) {
	rlockmem(vm);
	dword a = dwfetchl(vm);
	word r1 = dwfetchr(vm);
	word rd = dwfetchr(vm);
	frlockmem(vm);
	word res;
	udwordcmp(a, dload(vm, r1), &res);
	rstore(vm, rd, res);
}

/* unsigned cmp(double reg, inline) -> reg */
static inline __attribute__((always_inline)) void opcode_dwucmpdlr (struct vm *vm) {
	rlockmem(vm);
	word r0 = dwfetchr(vm);
	dword b = dwfetchl(vm);
	word rd = dwfetchr(vm);
	frlockmem(vm);
	word res;
	udwordcmp(dload(vm, r0), b, &res);
	rstore(vm, rd, res);
}
