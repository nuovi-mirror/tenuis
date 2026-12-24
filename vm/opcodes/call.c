#include "vm.h"
#include "../locks.c"

#define CALLMAX 8

static inline __attribute__((always_inline)) void docall (struct vm *vm, const word n,
		const char *kinds, const char tkind, const char rkind) {
	wlockmem(vm);
	word arg[CALLMAX + 2];
	for (word i = 0; i < n; i++) arg[i] = hload(vm, ++vm->pc);
	word target = hload(vm, ++vm->pc);
	word ret = hload(vm, ++vm->pc);
	if (tkind == 'r') target = rload(vm, target);
	if (rkind == 'r') ret = rload(vm, ret);

	word sp = spload(vm);
	word frame[CALLMAX + 2];
	/* frame[0] is pushed first: the last argument */
	for (word i = 0; i < n; i++) {
		word src = n - 1 - i;
		word v = arg[src];
		/* r63 reads as it would between the pushes */
		if (kinds[src] == 'r') v = v == 63 ? sp + i : rload(vm, v);
		else if (kinds[src] == 'h') v = hload(vm, v);
		frame[i] = v;
	}
	frame[n] = n;
	frame[n + 1] = ret;

	/* check the whole frame before writing any of it */
	checkrange(vm, sp + 1, n + 2);
	checkperm(vm, sp + 1, n + 2, VMPERM_W);
	for (word i = 0; i < n + 2; i++) hstore(vm, sp + 1 + i, frame[i]);
	spstore(vm, sp + n + 2);
	fwlockmem(vm);
	vm->pc = target - 1;
}

#define CALL(name, n, kinds, t, r) \
static inline __attribute__((always_inline)) void opcode_##name (struct vm *vm) { \
	docall(vm, n, kinds, t, r); \
}

CALL(call0ll, 0, "", 'l', 'l')
CALL(call0lr, 0, "", 'l', 'r')
CALL(call0rl, 0, "", 'r', 'l')
CALL(call0rr, 0, "", 'r', 'r')
CALL(call1lll, 1, "l", 'l', 'l')
CALL(call1llr, 1, "l", 'l', 'r')
CALL(call1lrl, 1, "l", 'r', 'l')
CALL(call1lrr, 1, "l", 'r', 'r')
CALL(call1rll, 1, "r", 'l', 'l')
CALL(call1rlr, 1, "r", 'l', 'r')
CALL(call1rrl, 1, "r", 'r', 'l')
CALL(call1rrr, 1, "r", 'r', 'r')
CALL(call1hll, 1, "h", 'l', 'l')
CALL(call1hlr, 1, "h", 'l', 'r')
CALL(call1hrl, 1, "h", 'r', 'l')
CALL(call1hrr, 1, "h", 'r', 'r')
CALL(call2llll, 2, "ll", 'l', 'l')
CALL(call2lllr, 2, "ll", 'l', 'r')
CALL(call2llrl, 2, "ll", 'r', 'l')
CALL(call2llrr, 2, "ll", 'r', 'r')
CALL(call2lrll, 2, "lr", 'l', 'l')
CALL(call2lrlr, 2, "lr", 'l', 'r')
CALL(call2lrrl, 2, "lr", 'r', 'l')
CALL(call2lrrr, 2, "lr", 'r', 'r')
CALL(call2lhll, 2, "lh", 'l', 'l')
CALL(call2lhlr, 2, "lh", 'l', 'r')
CALL(call2lhrl, 2, "lh", 'r', 'l')
CALL(call2lhrr, 2, "lh", 'r', 'r')
CALL(call2rlll, 2, "rl", 'l', 'l')
CALL(call2rllr, 2, "rl", 'l', 'r')
CALL(call2rlrl, 2, "rl", 'r', 'l')
CALL(call2rlrr, 2, "rl", 'r', 'r')
CALL(call2rrll, 2, "rr", 'l', 'l')
CALL(call2rrlr, 2, "rr", 'l', 'r')
CALL(call2rrrl, 2, "rr", 'r', 'l')
CALL(call2rrrr, 2, "rr", 'r', 'r')
CALL(call2rhll, 2, "rh", 'l', 'l')
CALL(call2rhlr, 2, "rh", 'l', 'r')
CALL(call2rhrl, 2, "rh", 'r', 'l')
CALL(call2rhrr, 2, "rh", 'r', 'r')
CALL(call2hlll, 2, "hl", 'l', 'l')
CALL(call2hllr, 2, "hl", 'l', 'r')
CALL(call2hlrl, 2, "hl", 'r', 'l')
CALL(call2hlrr, 2, "hl", 'r', 'r')
CALL(call2hrll, 2, "hr", 'l', 'l')
CALL(call2hrlr, 2, "hr", 'l', 'r')
CALL(call2hrrl, 2, "hr", 'r', 'l')
CALL(call2hrrr, 2, "hr", 'r', 'r')
CALL(call2hhll, 2, "hh", 'l', 'l')
CALL(call2hhlr, 2, "hh", 'l', 'r')
CALL(call2hhrl, 2, "hh", 'r', 'l')
CALL(call2hhrr, 2, "hh", 'r', 'r')
CALL(call3lllll, 3, "lll", 'l', 'l')
CALL(call3llllr, 3, "lll", 'l', 'r')
CALL(call3lllrl, 3, "lll", 'r', 'l')
CALL(call3lllrr, 3, "lll", 'r', 'r')
CALL(call3rrrll, 3, "rrr", 'l', 'l')
CALL(call3rrrlr, 3, "rrr", 'l', 'r')
CALL(call3rrrrl, 3, "rrr", 'r', 'l')
CALL(call3rrrrr, 3, "rrr", 'r', 'r')
CALL(call3hhhll, 3, "hhh", 'l', 'l')
CALL(call3hhhlr, 3, "hhh", 'l', 'r')
CALL(call3hhhrl, 3, "hhh", 'r', 'l')
CALL(call3hhhrr, 3, "hhh", 'r', 'r')
CALL(call4llllll, 4, "llll", 'l', 'l')
CALL(call4lllllr, 4, "llll", 'l', 'r')
CALL(call4llllrl, 4, "llll", 'r', 'l')
CALL(call4llllrr, 4, "llll", 'r', 'r')
CALL(call4rrrrll, 4, "rrrr", 'l', 'l')
CALL(call4rrrrlr, 4, "rrrr", 'l', 'r')
CALL(call4rrrrrl, 4, "rrrr", 'r', 'l')
CALL(call4rrrrrr, 4, "rrrr", 'r', 'r')
CALL(call4hhhhll, 4, "hhhh", 'l', 'l')
CALL(call4hhhhlr, 4, "hhhh", 'l', 'r')
CALL(call4hhhhrl, 4, "hhhh", 'r', 'l')
CALL(call4hhhhrr, 4, "hhhh", 'r', 'r')
CALL(call5lllllll, 5, "lllll", 'l', 'l')
CALL(call5llllllr, 5, "lllll", 'l', 'r')
CALL(call5lllllrl, 5, "lllll", 'r', 'l')
CALL(call5lllllrr, 5, "lllll", 'r', 'r')
CALL(call5rrrrrll, 5, "rrrrr", 'l', 'l')
CALL(call5rrrrrlr, 5, "rrrrr", 'l', 'r')
CALL(call5rrrrrrl, 5, "rrrrr", 'r', 'l')
CALL(call5rrrrrrr, 5, "rrrrr", 'r', 'r')
CALL(call5hhhhhll, 5, "hhhhh", 'l', 'l')
CALL(call5hhhhhlr, 5, "hhhhh", 'l', 'r')
CALL(call5hhhhhrl, 5, "hhhhh", 'r', 'l')
CALL(call5hhhhhrr, 5, "hhhhh", 'r', 'r')
CALL(call6llllllll, 6, "llllll", 'l', 'l')
CALL(call6lllllllr, 6, "llllll", 'l', 'r')
CALL(call6llllllrl, 6, "llllll", 'r', 'l')
CALL(call6llllllrr, 6, "llllll", 'r', 'r')
CALL(call6rrrrrrll, 6, "rrrrrr", 'l', 'l')
CALL(call6rrrrrrlr, 6, "rrrrrr", 'l', 'r')
CALL(call6rrrrrrrl, 6, "rrrrrr", 'r', 'l')
CALL(call6rrrrrrrr, 6, "rrrrrr", 'r', 'r')
CALL(call6hhhhhhll, 6, "hhhhhh", 'l', 'l')
CALL(call6hhhhhhlr, 6, "hhhhhh", 'l', 'r')
CALL(call6hhhhhhrl, 6, "hhhhhh", 'r', 'l')
CALL(call6hhhhhhrr, 6, "hhhhhh", 'r', 'r')
CALL(call7lllllllll, 7, "lllllll", 'l', 'l')
CALL(call7llllllllr, 7, "lllllll", 'l', 'r')
CALL(call7lllllllrl, 7, "lllllll", 'r', 'l')
CALL(call7lllllllrr, 7, "lllllll", 'r', 'r')
CALL(call7rrrrrrrll, 7, "rrrrrrr", 'l', 'l')
CALL(call7rrrrrrrlr, 7, "rrrrrrr", 'l', 'r')
CALL(call7rrrrrrrrl, 7, "rrrrrrr", 'r', 'l')
CALL(call7rrrrrrrrr, 7, "rrrrrrr", 'r', 'r')
CALL(call7hhhhhhhll, 7, "hhhhhhh", 'l', 'l')
CALL(call7hhhhhhhlr, 7, "hhhhhhh", 'l', 'r')
CALL(call7hhhhhhhrl, 7, "hhhhhhh", 'r', 'l')
CALL(call7hhhhhhhrr, 7, "hhhhhhh", 'r', 'r')
CALL(call8llllllllll, 8, "llllllll", 'l', 'l')
CALL(call8lllllllllr, 8, "llllllll", 'l', 'r')
CALL(call8llllllllrl, 8, "llllllll", 'r', 'l')
CALL(call8llllllllrr, 8, "llllllll", 'r', 'r')
CALL(call8rrrrrrrrll, 8, "rrrrrrrr", 'l', 'l')
CALL(call8rrrrrrrrlr, 8, "rrrrrrrr", 'l', 'r')
CALL(call8rrrrrrrrrl, 8, "rrrrrrrr", 'r', 'l')
CALL(call8rrrrrrrrrr, 8, "rrrrrrrr", 'r', 'r')
CALL(call8hhhhhhhhll, 8, "hhhhhhhh", 'l', 'l')
CALL(call8hhhhhhhhlr, 8, "hhhhhhhh", 'l', 'r')
CALL(call8hhhhhhhhrl, 8, "hhhhhhhh", 'r', 'l')
CALL(call8hhhhhhhhrr, 8, "hhhhhhhh", 'r', 'r')
