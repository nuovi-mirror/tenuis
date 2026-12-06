#ifndef arith_c_
#define arith_c_
#include "vm.h"

static inline word sdivw (word a, word b) {
	if ((sword)b == -1) return (word)0 - a;
	return (word)((sword)a / (sword)b);
}

static inline word smodw (word a, word b) {
	if ((sword)b == -1) return 0;
	return (word)((sword)a % (sword)b);
}

static inline dword sdivd (dword a, dword b) {
	if ((sdword)b == -1) return (dword)0 - a;
	return (dword)((sdword)a / (sdword)b);
}

static inline dword smodd (dword a, dword b) {
	if ((sdword)b == -1) return 0;
	return (dword)((sdword)a % (sdword)b);
}

static inline word lshiftw (word a, word n) {
	return a << (n & 31u);
}

static inline word rshiftw (word a, word n) {
	return a >> (n & 31u);
}

static inline dword lshiftd (dword a, dword n) {
	return a << (n & 63u);
}

static inline dword rshiftd (dword a, dword n) {
	return a >> (n & 63u);
}

static inline word arshiftw (word a, word n) {
	n &= 31u;
	return (a >> n) | (((word)0 - (a >> 31)) << 1 << (31u - n));
}

static inline dword arshiftd (dword a, dword n) {
	n &= 63u;
	return (a >> n) | (((dword)0 - (a >> 63)) << 1 << (63u - n));
}

#endif
