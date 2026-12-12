#ifndef h_perms_
#define h_perms_

#include "vm.h"

/* one bitmap each for R, W and X, one bit per heap word */

static inline __attribute__((always_inline)) int permbit (const struct vm *vm, word address, byte need) {
	return (vm->perms[__builtin_ctz(need)][address >> 6] >> (address & 63)) & 1;
}

/* nonzero if every word of the range has the permission. the range must be in bounds */
static inline __attribute__((always_inline)) int permrange (const struct vm *vm, word address, dword count, byte need) {
	if (count == 0) return 1;
	if (count == 1) return permbit(vm, address, need);

	const dword *map = vm->perms[__builtin_ctz(need)];
	dword end = (dword)address + count - 1;
	dword i = address >> 6, last = end >> 6;
	dword head = ~0ULL << (address & 63);
	dword tail = ~0ULL >> (63 - (end & 63));

	if (i == last) return (map[i] & head & tail) == (head & tail);

	dword missing = head & ~map[i];
	for (i++; i < last; i++) missing |= ~map[i];
	missing |= tail & ~map[last];
	return missing == 0;
}

static inline void permset (struct vm *vm, word address, dword count, byte perm) {
	if (count == 0) return;

	dword end = (dword)address + count - 1;
	dword first = address >> 6, last = end >> 6;

	for (int p = 0; p < 3; p++)
		for (dword i = first; i <= last; i++) {
			dword mask = ~0ULL;
			if (i == first) mask &= ~0ULL << (address & 63);
			if (i == last) mask &= ~0ULL >> (63 - (end & 63));

			if (perm & (1u << p)) vm->perms[p][i] |= mask;
			else vm->perms[p][i] &= ~mask;
		}
}

#endif
