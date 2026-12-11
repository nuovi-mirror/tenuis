#ifndef arith_c_
#define arith_c_
#include "vm.h"

static inline __attribute__((always_inline)) word sdivw (word a, word b) {
	if ((sword)b == -1) return (word)0 - a;
	return (word)((sword)a / (sword)b);
}

static inline __attribute__((always_inline)) word smodw (word a, word b) {
	if ((sword)b == -1) return 0;
	return (word)((sword)a % (sword)b);
}

static inline __attribute__((always_inline)) dword sdivd (dword a, dword b) {
	if ((sdword)b == -1) return (dword)0 - a;
	return (dword)((sdword)a / (sdword)b);
}

static inline __attribute__((always_inline)) dword smodd (dword a, dword b) {
	if ((sdword)b == -1) return 0;
	return (dword)((sdword)a % (sdword)b);
}

static inline __attribute__((always_inline)) word udivw (word a, word b) {
	return a / b;
}

static inline __attribute__((always_inline)) word umodw (word a, word b) {
	return a % b;
}

static inline __attribute__((always_inline)) dword udivd (dword a, dword b) {
	return a / b;
}

static inline __attribute__((always_inline)) dword umodd (dword a, dword b) {
	return a % b;
}

static inline __attribute__((always_inline)) word lshiftw (word a, word n) {
	return a << (n & 31u);
}

static inline __attribute__((always_inline)) word rshiftw (word a, word n) {
	return a >> (n & 31u);
}

static inline __attribute__((always_inline)) dword lshiftd (dword a, dword n) {
	return a << (n & 63u);
}

static inline __attribute__((always_inline)) dword rshiftd (dword a, dword n) {
	return a >> (n & 63u);
}

static inline __attribute__((always_inline)) word arshiftw (word a, word n) {
	n &= 31u;
	return (a >> n) | (((word)0 - (a >> 31)) << 1 << (31u - n));
}

static inline __attribute__((always_inline)) dword arshiftd (dword a, dword n) {
	n &= 63u;
	return (a >> n) | (((dword)0 - (a >> 63)) << 1 << (63u - n));
}

/* the low byte of a as a word, bit 7 copied up through bit 31 */
static inline __attribute__((always_inline)) word sextb (word a) {
	return ((a & 0xFFu) ^ 0x80u) - 0x80u;
}

/* a word as a dword, bit 31 copied up through bit 63 */
static inline __attribute__((always_inline)) dword sextw (word a) {
	return ((dword)a ^ 0x80000000u) - 0x80000000u;
}

#endif
