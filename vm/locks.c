#ifndef locks_c_
#define locks_c_
#include "vm.h"
#include "lockdefs.h"
#include <stdatomic.h>

/* memory locking structure; call rlockmem() before reading memory and
 * wlockmem() before writting it, calling frlockmem() and fwlockmem()
 * to unlock them respecivly */

/* counter readers shows the number of readers currently and one to
 * show if a writter is requesting. If a writter is requesting, a
 * reader must wait until they stop. When a writter is requesting, it
 * must wait until the reader counter hits zero. This makes it so there
 * can be many readers with only one writter, which is the most common
 * path here */

/* XXX C11 needed for this; could be replaced by a POSIX
 * backend, but this method is easier to reason about */

#ifndef VM_MULTI
#define VM_MULTI(vm) ((vm)->multi)
#endif

static inline __attribute__((always_inline)) void checkreg (struct vm *vm, word num) {
	if (num >= (word)vm->reglim) regfail(vm, num);
	if (num < 64 && !((vm->regmask >> num) & 1)) regfail(vm, num);
}

static inline __attribute__((always_inline)) word rload (struct vm *vm, word reg) {
	checkreg(vm, reg);
	return vm->registers[reg];
}

static inline __attribute__((always_inline)) void rstore (struct vm *vm, word reg, word value) {
	checkreg(vm, reg);
	vm->registers[reg] = value;
}

/* user mode used to restrict actions on sp, so these were added to bypass
 * that. mostly dead now but hang around. */
static inline __attribute__((always_inline)) word spload (struct vm *vm) {
	return vm->registers[63];
}

static inline __attribute__((always_inline)) void spstore (struct vm *vm, word value) {
	vm->registers[63] = value;
}

static inline __attribute__((always_inline)) void checkdreg (struct vm *vm, word num) {
	if (num >= VMNDREGS) {
		vm->error = VMERRFATAL;
		vm->errcode = VMERRCODEINVALDREG;
		vm->errmsg = "Invalid Double Register!";
		faultargs(vm, num, 0, 0);
		error(vm);
	}
}

static inline __attribute__((always_inline)) dword dload (struct vm *vm, word reg) {
	checkdreg(vm, reg);
	return vm->dregisters[reg];
}

static inline __attribute__((always_inline)) void dstore (struct vm *vm, word reg, dword value) {
	checkdreg(vm, reg);
	vm->dregisters[reg] = value;
}

static inline __attribute__((always_inline)) word xlate (struct vm *vm, word address) {
	if (MM_ACTIVE(vm)) return mm_xlate_slow(vm, address);
	return address;
}

/* checkaddr takes a physical address, as do the heap accesses it guards.
 * the range checks that follow take virtual ones */
static inline __attribute__((always_inline)) void checkaddr (struct vm *vm, word address, word vaddr, dword vcount, byte need) {
	if (address >= vm->heapsize) {
		faultargs(vm, vaddr, need, (word)vcount);
		vm->error = VMERRFATAL;
		vm->errcode = VMERRCODEHEAPOVERRUN;
		vm->errmsg = "Heap Overflow!";
		error(vm);
	}
}

static inline __attribute__((always_inline)) void checkrange (struct vm *vm, word address, word count, byte need) {
	if (MM_ACTIVE(vm)) {
		mm_checkrange(vm, address, count, need);
		return;
	}
	if ((dword)address + count > vm->heapsize) {
		faultargs(vm, address, need, count);
		vm->error = VMERRFATAL;
		vm->errcode = VMERRCODEHEAPOVERRUN;
		vm->errmsg = "Heap Overflow!";
		error(vm);
	}
}

static inline __attribute__((always_inline)) void checkbrange (struct vm *vm, word baddr, dword count, byte need) {
	if (count == 0) return;

	/* with a map, the words the bytes sit in are what gets checked */
	if (MM_ACTIVE(vm) && count <= 0xFFFFFFFFu) {
		dword first = baddr >> 2;
		dword last = ((dword)baddr + count - 1) >> 2;
		mm_checkrange(vm, (word)first, last - first + 1, need);
		return;
	}
	if (count > 0xFFFFFFFFu ||
	    (dword)baddr + count > (dword)vm->heapsize * 4) {
		faultargs(vm, baddr >> 2, need, (word)((((dword)baddr & 3) + count + 3) >> 2));
		vm->error = VMERRFATAL;
		vm->errcode = VMERRCODEHEAPOVERRUN;
		vm->errmsg = "Heap Overflow!";
		error(vm);
	}
}

#include "perms.h"

/* the physical range, which must be in the heap */
static inline __attribute__((always_inline)) void checkpermp (struct vm *vm, word address, dword count, byte need, word vaddr) {
#ifndef NO_MEMGUARD
	if (!permrange(vm, address, count, need)) permfail(vm, address, count, vaddr, count, need);
#else
	(void)vm; (void)address; (void)count; (void)need;
#endif
}

/* the virtual range, which has been through checkrange */
static inline __attribute__((always_inline)) void checkperm (struct vm *vm, word address, dword count, byte need) {
#ifndef NO_MEMGUARD
	if (MM_ACTIVE(vm)) {
		mm_checkperm(vm, address, count, need);
		return;
	}
#endif
	checkpermp(vm, address, count, need, address);
}

/* permrange, permany and permset over a virtual range; the permission maps
 * themselves are indexed by physical word */
static inline __attribute__((always_inline)) int vpermrange (struct vm *vm, word address, dword count, byte need) {
	if (MM_ACTIVE(vm)) return mm_permrange(vm, address, count, need);
	return permrange(vm, address, count, need);
}

static inline __attribute__((always_inline)) int vpermany (struct vm *vm, word address, dword count, byte need) {
	if (MM_ACTIVE(vm)) return mm_permany(vm, address, count, need);
	return permany(vm, address, count, need);
}

static inline __attribute__((always_inline)) void vpermset (struct vm *vm, word address, dword count, byte perm) {
	if (MM_ACTIVE(vm)) {
		mm_permset(vm, address, count, perm);
		return;
	}
	permset(vm, address, count, perm);
}

static inline __attribute__((always_inline)) word hload (struct vm *vm, word address) {
	word v = address;
	address = xlate(vm, v);
	checkaddr(vm, address, v, 1, VMPERM_R);
	checkpermp(vm, address, 1, VMPERM_R, v);
	return vm->heap[address];
}

static inline __attribute__((always_inline)) void hstore (struct vm *vm, word address, word data) {
	word v = address;
	address = xlate(vm, v);
	checkaddr(vm, address, v, 1, VMPERM_W);
	checkpermp(vm, address, 1, VMPERM_W, v);
	vm->heap[address] = data;
}

/* double word stuff */
static inline __attribute__((always_inline)) dword hdload (struct vm *vm, word address) {
	if (MM_ACTIVE(vm)) return mm_hdload(vm, address);
	checkrange(vm, address, 2, VMPERM_R);
	checkpermp(vm, address, 2, VMPERM_R, address);
	return ((dword)vm->heap[address] << 32) | vm->heap[address + 1];
}

static inline __attribute__((always_inline)) void hdstore (struct vm *vm, word address, dword data) {
	if (MM_ACTIVE(vm)) {
		mm_hdstore(vm, address, data);
		return;
	}
	checkrange(vm, address, 2, VMPERM_W);
	checkpermp(vm, address, 2, VMPERM_W, address);
	vm->heap[address] = (word)(data >> 32);
	vm->heap[address + 1] = (word)data;
}

/* lockings */
static inline __attribute__((always_inline)) void rlockmem (struct vm *vm) {
	if (VM_MULTI(vm) == 0) return;
	for (;;) {
		while (atomic_load(&writelock) == 1) ;	/* wait for no writers */
		atomic_fetch_add(&readers, 1);		/* add a reader */
		if (atomic_load(&writelock) == 0) break;
		atomic_fetch_sub(&readers, 1);		/* a writer got in; back off */
	}
	vm->lk = 1;
}

static inline __attribute__((always_inline)) void frlockmem (struct vm *vm) {
	if (VM_MULTI(vm) == 0) return;
	atomic_fetch_sub(&readers, 1);		/* remove a reader */
	vm->lk = 0;
}

static inline __attribute__((always_inline)) void wlockmem (struct vm *vm) {
	if (VM_MULTI(vm) == 0) return;
	while (atomic_exchange(&writelock, 1) == 1) ;	/* test and set in one step */
	while (atomic_load(&readers) > 0) ;	/* wait for readers */
	vm->lk = 2;
}

static inline __attribute__((always_inline)) void fwlockmem (struct vm *vm) {
	if (VM_MULTI(vm) == 0) return;
	atomic_store(&writelock, 0);		/* unlock write lock */
	vm->lk = 0;
}

#endif
