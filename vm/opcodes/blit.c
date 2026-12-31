#include "vm.h"
#include "../locks.c"

static inline __attribute__((always_inline)) byte blit_get (struct vm *vm, word baddr) {
	return (byte)(*bword(vm, baddr >> 2) >> (24 - 8 * (baddr & 3u)));
}

static inline __attribute__((always_inline)) void blit_words (struct vm *vm, word addr, word count, byte need) {
	checkrange(vm, addr, count, need);
	checkperm(vm, addr, count, need);
}

#define BLIT_ARGS(a, b, c, d) \
	word a##reg = hload(vm, ++vm->pc); \
	word b##reg = hload(vm, ++vm->pc); \
	word c##reg = hload(vm, ++vm->pc); \
	word d##reg = hload(vm, ++vm->pc); \
	word a = rload(vm, a##reg); \
	word b = rload(vm, b##reg); \
	word c = rload(vm, c##reg); \
	word d = rload(vm, d##reg);

/* word kernels */
enum { K_FILLKEY, K_COPYMASK, K_COPYKEY };

/* d[i] = value wherever bit i of bits, from the top, is set */
static inline __attribute__((always_inline)) void kmask (word *d, word bits, word value, word n) {
	if (n == 32 && bits == 0xFFFFFFFFu) {
		for (word i = 0; i < 32; i++) d[i] = value;
		return;
	}
	if (n < 32) bits &= ~(0xFFFFFFFFu >> n);
	for (word i = 0; bits; i++, bits <<= 1)
		if (bits & 0x80000000u) d[i] = value;
}

/* one word: what is to be stored at d, given the source word */
static inline __attribute__((always_inline)) word kpick (const int kind, word d, word s, word key) {
	if (kind == K_FILLKEY) return d == key ? d : s;
	if (kind == K_COPYMASK) return s == key ? d : s;
	return d == key ? d : s;
}

/* a run of n words. s is not read for a fill, which takes value instead */
static inline __attribute__((always_inline)) void krun (const int kind, word *d, const word *s, word value, word key, word n, int down) {
	if (kind == K_FILLKEY) for (word i = 0; i < n; i++) d[i] = kpick(kind, d[i], value, key);
	else if (down) for (word i = n; i > 0; i--) d[i - 1] = kpick(kind, d[i - 1], s[i - 1], key);
	else for (word i = 0; i < n; i++) d[i] = kpick(kind, d[i], s[i], key);
}

static inline __attribute__((always_inline)) void kwords (struct vm *vm, const int kind,
		word src, word dst, word value, word key, word n) {
	int down = kind != K_FILLKEY && dst > src;

	if (n == 0) return;
	if (!MM_ACTIVE(vm)) {
		krun(kind, vm->heap + dst, kind == K_FILLKEY ? NULL : vm->heap + src, value, key, n, down);
		return;
	}

	for (word k = 0; k < n; k++) {
		word i = down ? n - 1 - k : k;
		word *d = bword(vm, dst + i);
		krun(kind, d, kind == K_FILLKEY ? d : bword(vm, src + i), value, key, 1, 0);
	}
}

/* byte kernels */

/* 0xFF in each byte of x that equals that byte of key, 0 elsewhere */
static inline __attribute__((always_inline)) word beq (word x, word key) {
	word y = x ^ key;
	word t = (y & 0x7F7F7F7Fu) + 0x7F7F7F7Fu;

	return ((~(t | y | 0x7F7F7F7Fu)) >> 7) * 0xFFu;
}

/* k bytes of dst from element i, k from 1 to 4 and within one word */
static inline __attribute__((always_inline)) void bchunk (struct vm *vm, const int kind, word src, word dst, word value, word key, word i, word k) {
	word d = bget(vm, dst + i, k);
	word s = kind == K_FILLKEY ? value : bget(vm, src + i, k);
	word keep = beq(kind == K_COPYMASK ? s : d, key);

	bput(vm, dst + i, k, (d & keep) | (s & ~keep));
}

static inline __attribute__((always_inline)) void kbytes (struct vm *vm, const int kind, word src, word dst, word value, word key, word n) {
	int down = kind != K_FILLKEY && dst > src;
	word head, words, tail;

	bsplit(dst, n, &head, &words, &tail);
	value = (value & 0xFFu) * 0x01010101u;
	key = (key & 0xFFu) * 0x01010101u;

	if (!down && head) bchunk(vm, kind, src, dst, value, key, 0, head);
	if (down && tail) bchunk(vm, kind, src, dst, value, key, n - tail, tail);
	for (word w = 0; w < words; w++) {
		word i = head + 4 * (down ? words - 1 - w : w);
		bchunk(vm, kind, src, dst, value, key, i, 4);
	}

	if (!down && tail) bchunk(vm, kind, src, dst, value, key, n - tail, tail);
	if (down && head) bchunk(vm, kind, src, dst, value, key, 0, head);
}

/* if (mask bit i) dst[i] = value */
static inline __attribute__((always_inline)) void opcode_loopfillmask (struct vm *vm) {
	wlockmem(vm);
	BLIT_ARGS(value, dst, mask, count)

	blit_words(vm, dst, count, VMPERM_W);
	blit_words(vm, mask, count / 32 + (count % 32 != 0), VMPERM_R);

	for (word i = 0; i < count; i += 32) {
		word bits = *bword(vm, mask + i / 32);
		word n = count - i < 32 ? count - i : 32;

		if (!bits) continue;
		if (!MM_ACTIVE(vm)) {
			kmask(vm->heap + dst + i, bits, value, n);
		} else {
			for (word j = 0; j < n; j++)
				if (bits & (0x80000000u >> j)) *bword(vm, dst + i + j) = value;
		}
		if (count - i <= 32) break;	/* i += 32 could wrap */
	}
	fwlockmem(vm);
}

/* the four bits of a nibble, top first, spread out to a byte each */
static const word nibblebytes[16] = {
	0x00000000u, 0x000000FFu, 0x0000FF00u, 0x0000FFFFu,
	0x00FF0000u, 0x00FF00FFu, 0x00FFFF00u, 0x00FFFFFFu,
	0xFF000000u, 0xFF0000FFu, 0xFF00FF00u, 0xFF00FFFFu,
	0xFFFF0000u, 0xFFFF00FFu, 0xFFFFFF00u, 0xFFFFFFFFu,
};

/* k bytes of dst from element i under the mask bitmap at byte address mask */
static inline __attribute__((always_inline)) void mchunk (struct vm *vm, word dst, word mask,
		word value, word i, word k) {
	word bit = i & 7u;
	word win = (word)blit_get(vm, mask + i / 8) << 8;

	/* the next mask byte only if the chunk runs into it */
	if (bit + k > 8) win |= blit_get(vm, mask + i / 8 + 1);

	word pick = nibblebytes[(win >> (12 - bit)) & 0xFu] & topmask(k);
	if (!pick) return;
	word d = bget(vm, dst + i, k);
	bput(vm, dst + i, k, (d & ~pick) | (value & pick));
}

static inline __attribute__((always_inline)) void opcode_loopfillmaskb (struct vm *vm) {
	wlockmem(vm);
	BLIT_ARGS(value, dst, mask, count)

	checkbytes(vm, dst, count, VMPERM_W);
	checkbytes(vm, mask, count / 8 + (count % 8 != 0), VMPERM_R);

	word head, words, tail;
	bsplit(dst, count, &head, &words, &tail);
	value = (value & 0xFFu) * 0x01010101u;

	if (head) mchunk(vm, dst, mask, value, 0, head);
	for (word w = 0; w < words; w++) mchunk(vm, dst, mask, value, head + 4 * w, 4);
	if (tail) mchunk(vm, dst, mask, value, count - tail, tail);
	fwlockmem(vm);
}

/* dst[i] = value unless dst[i] == key */
static inline __attribute__((always_inline)) void opcode_loopfillkey (struct vm *vm) {
	wlockmem(vm);
	BLIT_ARGS(value, dst, key, count)

	blit_words(vm, dst, count, VMPERM_R);
	blit_words(vm, dst, count, VMPERM_W);
	kwords(vm, K_FILLKEY, dst, dst, value, key, count);
	fwlockmem(vm);
}

static inline __attribute__((always_inline)) void opcode_loopfillkeyb (struct vm *vm) {
	wlockmem(vm);
	BLIT_ARGS(value, dst, key, count)

	checkbytes(vm, dst, count, VMPERM_R);
	checkbytes(vm, dst, count, VMPERM_W);
	kbytes(vm, K_FILLKEY, dst, dst, value, key, count);
	fwlockmem(vm);
}

/* copy src over dst, leaving out elements by a key */
#define KEYCOPY(name, CHECK, RUN, KIND) \
static inline __attribute__((always_inline)) void opcode_##name (struct vm *vm) { \
	wlockmem(vm); \
	BLIT_ARGS(src, dst, key, count) \
	CHECK(vm, src, count, VMPERM_R); \
	CHECK(vm, dst, count, VMPERM_R); \
	CHECK(vm, dst, count, VMPERM_W); \
	RUN(vm, KIND, src, dst, 0, key, count); \
	fwlockmem(vm); \
}

/* transparent blit: skip source elements equal to the key */
KEYCOPY(loopcopymask, blit_words, kwords, K_COPYMASK)
KEYCOPY(loopcopymaskb, checkbytes, kbytes, K_COPYMASK)

/* destination key: keep dst elements equal to the key */
KEYCOPY(loopcopykey, blit_words, kwords, K_COPYKEY)
KEYCOPY(loopcopykeyb, checkbytes, kbytes, K_COPYKEY)
