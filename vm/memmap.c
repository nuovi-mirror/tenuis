#include <stdlib.h>
#include <string.h>
#include "vm.h"
#include "locks.c"

/* virtual memory implementation */

#define MMSPACE 0x100000000ULL	/* the virtual address space: 2^32 words */

static void mmfault (struct vm *vm, unsigned int code, const char *msg) {
	vm->error = VMERRFATAL;
	vm->errcode = code;
	vm->errmsg = msg;
	error(vm);
	__builtin_unreachable();	/* a fatal error never returns */
}

/* index of the first extent that starts above v. the one that could cover
 * v is the one before it */
static unsigned int mmfind (const struct memmap *m, word v) {
	unsigned int lo = 0, hi = m->n;

	while (lo < hi) {
		unsigned int mid = lo + (hi - lo) / 2;
		if (m->ext[mid].v <= v) lo = mid + 1;
		else hi = mid;
	}
	return lo;
}

/* one word. the last extent that hit is tried first: instruction fetch and
 * stack traffic are very local */
word mm_xlate_slow (struct vm *vm, word v) {
	struct memmap *m = &vm->mm.cur;

	if (m->n != 0) {
		const struct mmext *e = &m->ext[m->hint];
		if ((word)(v - e->v) < e->n) return e->p + (v - e->v);

		unsigned int i = mmfind(m, v);
		if (i != 0) {
			e = &m->ext[i - 1];
			if ((word)(v - e->v) < e->n) {
				m->hint = i - 1;
				return e->p + (v - e->v);
			}
		}
	}
	return v;
}

/* how many words from v on (at most count) sit side by side in physical
 * memory, and where the first of them is. an extent ends a run, and so does
 * the start of the next extent, which ends a stretch of identity */
dword mm_run (struct vm *vm, word v, dword count, word *p) {
	const struct memmap *m = &vm->mm.cur;
	unsigned int i = mmfind(m, v);
	dword end;

	if (i != 0 && (word)(v - m->ext[i - 1].v) < m->ext[i - 1].n) {
		const struct mmext *e = &m->ext[i - 1];
		*p = e->p + (v - e->v);
		end = (dword)e->v + e->n;
	} else {
		*p = v;
		end = i < m->n ? m->ext[i].v : MMSPACE;
	}

	dword run = end - v;
	return run < count ? run : count;
}

/* does the virtual range lie wholly inside the heap? never faults, for the
 * fault path and the debug dump, which must not fault themselves */
int mm_valid (struct vm *vm, word v, dword count) {
	if ((dword)v + count > MMSPACE) return 0;

	while (count != 0) {
		word p;
		dword run = mm_run(vm, v, count, &p);

		if ((dword)p + run > vm->heapsize) return 0;
		v += (word)run;
		count -= run;
	}
	return 1;
}

void mm_checkrange (struct vm *vm, word v, dword count, byte need) {
	if (!mm_valid(vm, v, count)) faultargs(vm, v, need, (word)count);
	if (!mm_valid(vm, v, count)) mmfault(vm, VMERRCODEHEAPOVERRUN, "Heap Overflow!");
}

/* the range must have been through mm_checkrange, so every run is in the
 * heap. the bounds are checked again anyway: a permission bitmap is indexed
 * by the address and must never be read past its end */
void mm_checkperm (struct vm *vm, word v, dword count, byte need) {
	const word start = v;
	const dword total = count;

	while (count != 0) {
		word p;
		dword run = mm_run(vm, v, count, &p);

		if ((dword)p + run > vm->heapsize) {
			faultargs(vm, start, need, (word)total);
			mmfault(vm, VMERRCODEHEAPOVERRUN, "Heap Overflow!");
		}
		if (!permrange(vm, p, run, need)) permfail(vm, p, run, start, total, need);
		v += (word)run;
		count -= run;
	}
}

/* these three mirror permrange, permany and permset over a virtual range */
int mm_permrange (struct vm *vm, word v, dword count, byte need) {
	while (count != 0) {
		word p;
		dword run = mm_run(vm, v, count, &p);

		if ((dword)p + run > vm->heapsize || !permrange(vm, p, run, need)) return 0;
		v += (word)run;
		count -= run;
	}
	return 1;
}

int mm_permany (struct vm *vm, word v, dword count, byte need) {
	while (count != 0) {
		word p;
		dword run = mm_run(vm, v, count, &p);

		if ((dword)p + run <= vm->heapsize && permany(vm, p, run, need)) return 1;
		v += (word)run;
		count -= run;
	}
	return 0;
}

void mm_permset (struct vm *vm, word v, dword count, byte perm) {
	while (count != 0) {
		word p;
		dword run = mm_run(vm, v, count, &p);

		if ((dword)p + run <= vm->heapsize) permset(vm, p, run, perm);
		v += (word)run;
		count -= run;
	}
}

/* double word access to a mapped address. the two words need not be next to
 * each other in physical memory, and each is checked as the word it is */
dword mm_hdload (struct vm *vm, word v) {
	if (v == 0xFFFFFFFFu) {
		faultargs(vm, v, VMPERM_R, 2);
		mmfault(vm, VMERRCODEHEAPOVERRUN, "Heap Overflow!");
	}

	word p0 = mm_xlate_slow(vm, v);
	word p1 = mm_xlate_slow(vm, v + 1);

	checkaddr(vm, p0, v, 2, VMPERM_R);
	checkaddr(vm, p1, v, 2, VMPERM_R);
	checkpermp(vm, p0, 1, VMPERM_R, v);
	checkpermp(vm, p1, 1, VMPERM_R, v);
	return ((dword)vm->heap[p0] << 32) | vm->heap[p1];
}

void mm_hdstore (struct vm *vm, word v, dword data) {
	if (v == 0xFFFFFFFFu) {
		faultargs(vm, v, VMPERM_W, 2);
		mmfault(vm, VMERRCODEHEAPOVERRUN, "Heap Overflow!");
	}

	word p0 = mm_xlate_slow(vm, v);
	word p1 = mm_xlate_slow(vm, v + 1);

	checkaddr(vm, p0, v, 2, VMPERM_W);
	checkaddr(vm, p1, v, 2, VMPERM_W);
	checkpermp(vm, p0, 1, VMPERM_W, v);
	checkpermp(vm, p1, 1, VMPERM_W, v);
	vm->heap[p0] = (word)(data >> 32);
	vm->heap[p1] = (word)data;
}

/* copy a run of words that does not move. when the destination is above
 * the source and they overlap, the copy has to go forward a word at a time so
 * that the words copied first are copied again, which is what the looped copy
 * has always done; anything else is a plain move */
static void copyrun (word *heap, word dst, word src, dword count) {
	if (dst > src && dst - src < count) {
		for (dword i = 0; i < count; i++) heap[dst + i] = heap[src + i];
	} else {
		memmove(heap + dst, heap + src, (size_t)count * sizeof(word));
	}
}

/* dst[i] = src[i] for i = 0, 1, ... in virtual addresses, which is the
 * looped copy with maps in play. both ranges must already be checked. a
 * chunk is as long as both sides stay in one run, and chunks go in order, so
 * the whole is still a copy in ascending order, aliasing included */
void mm_copy (struct vm *vm, word dst, word src, word count) {
	while (count != 0) {
		word ps, pd;
		dword rs = mm_run(vm, src, count, &ps);
		dword rd = mm_run(vm, dst, count, &pd);
		dword run = rs < rd ? rs : rd;

		copyrun(vm->heap, pd, ps, run);
		src += (word)run;
		dst += (word)run;
		count -= (word)run;
	}
}

int mm_equal (struct vm *vm, word a, word b, word count) {
	while (count != 0) {
		word pa, pb;
		dword ra = mm_run(vm, a, count, &pa);
		dword rb = mm_run(vm, b, count, &pb);
		dword run = ra < rb ? ra : rb;

		if (memcmp(vm->heap + pa, vm->heap + pb, (size_t)run * sizeof(word)) != 0) return 0;
		a += (word)run;
		b += (word)run;
		count -= (word)run;
	}
	return 1;
}

/* map virtual [v, v+count) onto physical [p, p+count). what the range
 * covered before is replaced: an extent that sticks out of it is cut back to
 * the part that does not. mapping a range onto itself is therefore the way
 * to take a mapping away. the new map is built on the side, so a fault leaves
 * the old one as it was */
void mm_map (struct vm *vm, word v, word count, word p) {
	struct memmap *m = &vm->mm.cur;

	if (count == 0) return;

	/* the physical side only matters for a real mapping: taking one away
	 * (p == v) works anywhere in the address space, the heap or not */
	dword vend = (dword)v + count;
	if (vend > MMSPACE || (p != v && (dword)p + count > vm->heapsize)) {
		faultargs(vm, vend > MMSPACE ? v : p, 0, count);
		mmfault(vm, VMERRCODEHEAPOVERRUN, "Heap Overflow!");
	}

	/* every old extent adds at most one piece, and cutting one out of the
	 * middle of an extent adds a second; the new extent is the last */
	unsigned int alloc = m->n + 3;
	struct mmext *tmp = malloc((size_t)alloc * sizeof(*tmp));
	if (tmp == NULL) { faultargs(vm, VMBADNOMEM, 0, 0); mmfault(vm, VMERRCODEMALFORMEDINPUT, "Out of memory!"); }

	struct mmext fresh = { v, p, count };
	int placed = (p == v);	/* the identity is the absence of an extent */
	unsigned int k = 0;

	for (unsigned int i = 0; i < m->n; i++) {
		struct mmext e = m->ext[i];
		dword eend = (dword)e.v + e.n;

		if (eend <= v || e.v >= vend) {		/* clear of the new range */
			if (!placed && e.v >= vend) {
				tmp[k++] = fresh;
				placed = 1;
			}
			tmp[k++] = e;
			continue;
		}

		/* overlapped: keep what lies before, then the new extent, then what lies after */
		if (e.v < v) {
			struct mmext left = { e.v, e.p, v - e.v };
			tmp[k++] = left;
		}
		if (!placed) {
			tmp[k++] = fresh;
			placed = 1;
		}
		if (eend > vend) {
			struct mmext right = { (word)vend, (word)(e.p + (vend - e.v)), (word)(eend - vend) };
			tmp[k++] = right;
		}
	}
	if (!placed) tmp[k++] = fresh;

	/* join neighbours that are side by side in both spaces, so that mapping
	 * a region a piece at a time does not use up the table */
	unsigned int j = 0;
	for (unsigned int i = 0; i < k; i++) {
		if (j != 0 &&
		    (dword)tmp[j - 1].v + tmp[j - 1].n == tmp[i].v &&
		    (dword)tmp[j - 1].p + tmp[j - 1].n == tmp[i].p &&
		    (dword)tmp[j - 1].n + tmp[i].n <= 0xFFFFFFFFu)	/* a length is a word */
			tmp[j - 1].n += tmp[i].n;
		else
			tmp[j++] = tmp[i];
	}
	k = j;

	if (k > VMMEMMAPEXTENTS) {
		free(tmp);
		{ faultargs(vm, VMBADMEMMAP, 0, 0); mmfault(vm, VMERRCODEMALFORMEDINPUT, "Memory map full!"); }
	}

	free(m->ext);
	if (k == 0) {
		free(tmp);
		tmp = NULL;
	}
	m->ext = tmp;
	m->n = k;
	m->cap = k == 0 ? 0 : alloc;
	m->hint = 0;
}

/* a copy of src that shares nothing with it; 0 on success */
static int mmcopy (struct memmap *dst, const struct memmap *src) {
	dst->n = src->n;
	dst->cap = src->n;
	dst->hint = 0;
	dst->ext = NULL;

	if (src->n == 0) return 0;

	dst->ext = malloc((size_t)src->n * sizeof(*dst->ext));
	if (dst->ext == NULL) {
		dst->n = dst->cap = 0;
		return -1;
	}
	memcpy(dst->ext, src->ext, (size_t)src->n * sizeof(*dst->ext));
	return 0;
}

static void mmdrop (struct memmap *m) {
	free(m->ext);
	m->ext = NULL;
	m->n = m->cap = m->hint = 0;
}

/* keep a copy of the current map under id, replacing whatever was there */
void mm_save (struct vm *vm, word id) {
	if (id >= VMNMEMMAPS) { faultargs(vm, VMBADMEMMAP, 0, 0); mmfault(vm, VMERRCODEMALFORMEDINPUT, "Invalid memory map ID!"); }

	struct memmap *snap = malloc(sizeof(*snap));
	if (snap == NULL) { faultargs(vm, VMBADNOMEM, 0, 0); mmfault(vm, VMERRCODEMALFORMEDINPUT, "Out of memory!"); }

	if (mmcopy(snap, &vm->mm.cur) != 0) {
		free(snap);
		{ faultargs(vm, VMBADNOMEM, 0, 0); mmfault(vm, VMERRCODEMALFORMEDINPUT, "Out of memory!"); }
	}

	if (vm->mm.saved[id] != NULL) {
		mmdrop(vm->mm.saved[id]);
		free(vm->mm.saved[id]);
	}
	vm->mm.saved[id] = snap;
}

/* make the current map a copy of the one saved under id. the saved one is
 * left alone, so it can be restored again, and later changes to the current
 * map never reach it */
void mm_restore (struct vm *vm, word id) {
	if (id >= VMNMEMMAPS) { faultargs(vm, VMBADMEMMAP, 0, 0); mmfault(vm, VMERRCODEMALFORMEDINPUT, "Invalid memory map ID!"); }
	if (vm->mm.saved[id] == NULL) { faultargs(vm, VMBADMEMMAP, 0, 0); mmfault(vm, VMERRCODEMALFORMEDINPUT, "Memory map not saved!"); }

	struct memmap fresh;
	if (mmcopy(&fresh, vm->mm.saved[id]) != 0) { faultargs(vm, VMBADNOMEM, 0, 0); mmfault(vm, VMERRCODEMALFORMEDINPUT, "Out of memory!"); }

	mmdrop(&vm->mm.cur);
	vm->mm.cur = fresh;
}

/* a deep copy of a thread's maps, taken by the parent when it starts a
 * thread, so that nothing is shared and the child's copy cannot change under
 * it. NULL when out of memory */
struct mmstate *mm_snapshot (const struct mmstate *src) {
	struct mmstate *snap = calloc(1, sizeof(*snap));
	if (snap == NULL) return NULL;

	if (mmcopy(&snap->cur, &src->cur) != 0) goto fail;

	for (int i = 0; i < VMNMEMMAPS; i++) {
		if (src->saved[i] == NULL) continue;

		snap->saved[i] = malloc(sizeof(*snap->saved[i]));
		if (snap->saved[i] == NULL) goto fail;
		if (mmcopy(snap->saved[i], src->saved[i]) != 0) {
			free(snap->saved[i]);
			snap->saved[i] = NULL;
			goto fail;
		}
	}
	return snap;

fail:
	free(snap->cur.ext);
	for (int i = 0; i < VMNMEMMAPS; i++) {
		if (snap->saved[i] == NULL) continue;
		free(snap->saved[i]->ext);
		free(snap->saved[i]);
	}
	free(snap);
	return NULL;
}

/* give a snapshot to a new thread, replacing the pointers it got when its
 * struct was copied from the parent's. frees the snapshot's own shell */
void mm_adopt (struct vm *vm, struct mmstate *snap) {
	vm->mm = *snap;
	free(snap);
}

void mm_free (struct vm *vm) {
	mmdrop(&vm->mm.cur);

	for (int i = 0; i < VMNMEMMAPS; i++) {
		if (vm->mm.saved[i] == NULL) continue;
		mmdrop(vm->mm.saved[i]);
		free(vm->mm.saved[i]);
		vm->mm.saved[i] = NULL;
	}
}
