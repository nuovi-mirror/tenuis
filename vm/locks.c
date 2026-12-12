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

/* the stack pointer as used by the stack instructions and iret; these
 * bypass checkreg since they need r63 even when a build's regmask
 * were ever to exclude it, which the default user mask does not */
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

static inline __attribute__((always_inline)) void checkaddr (struct vm *vm, word address) {
	if (address >= vm->heapsize) {
		vm->error = VMERRFATAL;
		vm->errcode = VMERRCODEHEAPOVERRUN;
		vm->errmsg = "Heap Overflow!";
		error(vm);
	}
}

static inline __attribute__((always_inline)) void checkrange (struct vm *vm, word address, word count) {
	if ((dword)address + count > vm->heapsize) {
		vm->error = VMERRFATAL;
		vm->errcode = VMERRCODEHEAPOVERRUN;
		vm->errmsg = "Heap Overflow!";
		error(vm);
	}
}

static inline __attribute__((always_inline)) void checkbrange (struct vm *vm, word baddr, dword count) {
	if (count == 0) return;
	if (count > 0xFFFFFFFFu ||
	    (dword)baddr + count > (dword)vm->heapsize * 4) {
		vm->error = VMERRFATAL;
		vm->errcode = VMERRCODEHEAPOVERRUN;
		vm->errmsg = "Heap Overflow!";
		error(vm);
	}
}

#include "perms.h"

static inline __attribute__((always_inline)) void checkperm (struct vm *vm, word address, dword count, byte need) {
#ifndef NO_MEMGUARD
	if (!permrange(vm, address, count, need)) permfail(vm, address, count);
#else
	(void)vm; (void)address; (void)count; (void)need;
#endif
}

static inline __attribute__((always_inline)) word hload (struct vm *vm, word address) {
	checkaddr(vm, address);
	checkperm(vm, address, 1, VMPERM_R);
	return vm->heap[address];
}

static inline __attribute__((always_inline)) void hstore (struct vm *vm, word address, word data) {
	checkaddr(vm, address);
	checkperm(vm, address, 1, VMPERM_W);
	vm->heap[address] = data;
}

/* double word stuff */
static inline __attribute__((always_inline)) dword hdload (struct vm *vm, word address) {
	checkrange(vm, address, 2);
	checkperm(vm, address, 2, VMPERM_R);
	return ((dword)vm->heap[address] << 32) | vm->heap[address + 1];
}

static inline __attribute__((always_inline)) void hdstore (struct vm *vm, word address, dword data) {
	checkrange(vm, address, 2);
	checkperm(vm, address, 2, VMPERM_W);
	vm->heap[address] = (word)(data >> 32);
	vm->heap[address + 1] = (word)data;
}

/* lockings */
static inline __attribute__((always_inline)) void rlockmem (struct vm *vm) {
	if (VM_MULTI(vm) == 0) return;
	while (atomic_load(&writelock) == 1) ;	/* wait for no writers */
	atomic_fetch_add(&readers, 1);		/* add a reader */
	vm->lk = 1;
}

static inline __attribute__((always_inline)) void frlockmem (struct vm *vm) {
	if (VM_MULTI(vm) == 0) return;
	atomic_fetch_sub(&readers, 1);		/* remove a reader */
	vm->lk = 0;
}

static inline __attribute__((always_inline)) void wlockmem (struct vm *vm) {
	if (VM_MULTI(vm) == 0) return;
	while (atomic_load(&writelock) == 1) ;  /* wait for write lock */
	atomic_store(&writelock, 1);		/* lock the write lock */
	while (atomic_load(&readers) > 0) ;	/* wait for readers */
	vm->lk = 2;
}

static inline __attribute__((always_inline)) void fwlockmem (struct vm *vm) {
	if (VM_MULTI(vm) == 0) return;
	atomic_store(&writelock, 0);		/* unlock write lock */
	vm->lk = 0;
}

#endif
