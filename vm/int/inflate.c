#include <stdint.h>
#include <stdlib.h>
#include "vm.h"
#include "int.h"
#include "inflate.h"
#include "../locks.c"

#define NSTREAMS	16
#define CHUNK		4096u

struct inflate_table {
	struct zstream *s[NSTREAMS];
};

static struct zstream *lookup (struct vm *vm, word h) {
	if (vm->inflate == NULL || h >= NSTREAMS) return NULL;
	return vm->inflate->s[h];
}

static word zopen (struct vm *vm, word format) {
	if (format > F_GZIP) return (word)Z_BADHEADER;
	if (vm->inflate == NULL) return (word)Z_NOMEM;

	for (word h = 0; h < NSTREAMS; h++) {
		if (vm->inflate->s[h] != NULL) continue;

		vm->inflate->s[h] = zstream_new((int)format);
		if (vm->inflate->s[h] == NULL) break;
		return h;
	}
	return (word)Z_NOMEM;
}

static void checkbuf (struct vm *vm, word baddr, word count, byte need_perm) {
	if (count == 0) return;
	checkbrange(vm, baddr, count, need_perm);

	word first = baddr >> 2;
	dword last = ((dword)baddr + count - 1) >> 2;
	checkperm(vm, first, last - first + 1, need_perm);
}

static word zpush (struct vm *vm, word h, word at) {
	struct zstream *s = lookup(vm, h);
	if (s == NULL) return (word)Z_BADHANDLE;

	word nextin = hload(vm, at), availin = hload(vm, at + 1);
	word nextout = hload(vm, at + 2), availout = hload(vm, at + 3);
	/* fault now, not after decoding, if the stream can't be written back */
	hstore(vm, at, nextin);
	hstore(vm, at + 1, availin);
	hstore(vm, at + 2, nextout);
	hstore(vm, at + 3, availout);
	checkbuf(vm, nextin, availin, VMPERM_R);
	checkbuf(vm, nextout, availout, VMPERM_W);

	uint8_t in[CHUNK], out[CHUNK];
	word used, made;
	int r;
	do {
		word n = availin < CHUNK ? availin : CHUNK;
		word m = availout < CHUNK ? availout : CHUNK;
		for (word i = 0; i < n; i++)
			in[i] = bread(vm, (nextin + i) / 4, (nextin + i) & 3u);

		struct zbuf io = { in, n, out, m };
		r = zstream_run(s, &io);
		used = n - (word)io.inlen;
		made = m - (word)io.outlen;

		for (word i = 0; i < made; i++)
			bwrite(vm, (nextout + i) / 4, (nextout + i) & 3u, out[i]);
		nextin += used;
		availin -= used;
		nextout += made;
		availout -= made;
	} while (r == Z_OK && (used != 0 || made != 0));

	hstore(vm, at, nextin);
	hstore(vm, at + 1, availin);
	hstore(vm, at + 2, nextout);
	hstore(vm, at + 3, availout);
	return (word)r;
}

static word zclose (struct vm *vm, word h) {
	struct zstream *s = lookup(vm, h);
	if (s == NULL) return (word)Z_BADHANDLE;

	zstream_free(s);
	vm->inflate->s[h] = NULL;
	return 0;
}

void inflatefree (struct vm *vm) {
	if (vm->inflate == NULL) return;
	for (int h = 0; h < NSTREAMS; h++) zstream_free(vm->inflate->s[h]);
	free(vm->inflate);
	vm->inflate = NULL;
}

void inflateinit (struct vm *vm) {
	vm->inflate = calloc(1, sizeof *vm->inflate);
}

void int_inflate (struct vm *vm) {
	word op = rload(vm, 0);
	word arg = rload(vm, 1);
	word r;

	/* one lock for the table and the guest's memory alike */
	wlockmem(vm);
	if (op == 0) r = zopen(vm, arg);
	else if (op == 1) r = zpush(vm, arg, rload(vm, 2));
	else if (op == 2) r = zclose(vm, arg);
	else r = (word)Z_BADHANDLE;
	fwlockmem(vm);

	rstore(vm, 0, r);
}
