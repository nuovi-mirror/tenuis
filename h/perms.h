#ifndef h_perms_
#define h_perms_

#include "vm.h"

/* a bit per word, rwxs; read, write, execute, staff */

static inline __attribute__((always_inline)) int permbit (const struct vm *vm, word address, byte need) {
	return (vm->view[__builtin_ctz(need)][address >> 6] >> (address & 63)) & 1;
}

/* nonzero if every word of the range has the permission. the range must be in bounds */
static inline __attribute__((always_inline)) int permrange (const struct vm *vm, word address, dword count, byte need) {
	if (count == 0) return 1;
	if (count == 1) return permbit(vm, address, need);

	const dword *map = vm->view[__builtin_ctz(need)];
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

/* nonzero if any word of the range has the permission in the raw maps,
 * whatever the current mode (used for the S bit). the range must be in bounds */
static inline int permany (const struct vm *vm, word address, dword count, byte need) {
	if (count == 0) return 0;

	const dword *map = vm->perms[__builtin_ctz(need)];
	dword end = (dword)address + count - 1;
	dword i = address >> 6, last = end >> 6;
	dword head = ~0ULL << (address & 63);
	dword tail = ~0ULL >> (63 - (end & 63));

	if (i == last) return (map[i] & head & tail) != 0;

	if (map[i] & head) return 1;
	for (i++; i < last; i++) if (map[i]) return 1;
	return (map[last] & tail) != 0;
}

static inline void permset (struct vm *vm, word address, dword count, byte perm) {
	if (count == 0) return;

	dword end = (dword)address + count - 1;
	dword first = address >> 6, last = end >> 6;

	for (int p = 0; p < VMNPERMS; p++)
		for (dword i = first; i <= last; i++) {
			dword mask = ~0ULL;
			if (i == first) mask &= ~0ULL << (address & 63);
			if (i == last) mask &= ~0ULL >> (63 - (end & 63));

			if (perm & (1u << p)) vm->perms[p][i] |= mask;
			else vm->perms[p][i] &= ~mask;
		}

	/* the user view is derived: whatever the raw map allows, minus staff words */
	for (dword i = first; i <= last; i++)
		for (int p = 0; p < 3; p++)
			vm->uperms[p][i] = vm->perms[p][i] & ~vm->perms[3][i];
}

/* switch between staff (0) and user (1) mode. every mode change goes
 * through here, so the maps and the register limit always match vm->user */
static inline void psetmode (struct vm *vm, unsigned int user) {
	vm->user = user;
	vm->reglim = user ? VM_USER_REGLIM : VM_STAFF_REGLIM;
	vm->regmask = user ? VM_USER_REGMASK : VM_STAFF_REGMASK;
#ifndef NO_MEMGUARD
	for (int p = 0; p < 3; p++) vm->view[p] = user ? vm->uperms[p] : vm->perms[p];
	vm->view[3] = vm->perms[3];
#endif
}

#endif
