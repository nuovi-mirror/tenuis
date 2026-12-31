#include "vm.h"
#include "../locks.c"

#if defined(__OpenBSD__)
#include <sys/types.h>	/* needed on BSD systems */
#include <sha2.h>
#define HOST_SHA256 1
typedef SHA2_CTX hsha_ctx;
#define hsha_init(c)           SHA256Init(c)
#define hsha_update(c, p, n)   SHA256Update(c, p, n)
#define hsha_final(out, c)     SHA256Final(out, c)
#elif defined(__NetBSD__) || defined(__FreeBSD__)
#if defined(__FreeBSD__)
#include <sys/types.h>	/* needed on BSD systems */
#include <sha256.h>
#else
#include <sys/types.h>	/* needed on BSD systems */
#include <sha2.h>
#endif
#define HOST_SHA256 1
typedef SHA256_CTX hsha_ctx;
#define hsha_init(c)           SHA256_Init(c)
#define hsha_update(c, p, n)   SHA256_Update(c, p, n)
#define hsha_final(out, c)     SHA256_Final(out, c)
#endif

#ifndef HOST_SHA256
#include <string.h>

/* ported from the older libsors/nullam/sha256.c,
 * which was ported from lonesha256 by BareRose
 * (https://github.com/BareRose/lonesha256).
 * CC0, relicensed to nuovi 4+, as the rest
 * of the repo */

static word ror32 (word x, word n) {
	return (x >> n) | (x << (32 - n));
}

static const word K[64] = {
	0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5,
	0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
	0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3,
	0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
	0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc,
	0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
	0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7,
	0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
	0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13,
	0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
	0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3,
	0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
	0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5,
	0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
	0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
	0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
};

static word load32h (const byte *y) {
	return ((word)y[0] << 24) | ((word)y[1] << 16) | ((word)y[2] << 8) | (word)y[3];
}

static void store32h (word x, byte *y) {
	y[0] = (byte)(x >> 24); y[1] = (byte)(x >> 16);
	y[2] = (byte)(x >> 8);  y[3] = (byte)x;
}

static void compress (word *state, const byte *buff) {
	word S[8], W[64], t0, t1;

	for (word i = 0; i < 8; i++) S[i] = state[i];
	for (word i = 0; i < 16; i++) W[i] = load32h(buff + 4 * i);
	for (word i = 16; i < 64; i++)
		W[i] = (ror32(W[i-2], 17) ^ ror32(W[i-2], 19) ^ (W[i-2] >> 10)) + W[i-7]
		     + (ror32(W[i-15], 7) ^ ror32(W[i-15], 18) ^ (W[i-15] >> 3)) + W[i-16];
	for (word i = 0; i < 64; i++) {
		t0 = S[7] + (ror32(S[4], 6) ^ ror32(S[4], 11) ^ ror32(S[4], 25))
		   + (S[6] ^ (S[4] & (S[5] ^ S[6]))) + K[i] + W[i];
		t1 = (ror32(S[0], 2) ^ ror32(S[0], 13) ^ ror32(S[0], 22))
		   + (((S[0] | S[1]) & S[2]) | (S[0] & S[1]));
		S[7] = S[6]; S[6] = S[5]; S[5] = S[4]; S[4] = S[3] + t0;
		S[3] = S[2]; S[2] = S[1]; S[1] = S[0]; S[0] = t0 + t1;
	}
	for (word i = 0; i < 8; i++) state[i] += S[i];
}

typedef struct {
	word state[8];
	byte buf[64];
	word buflen;
	dword total;
} hsha_ctx;

static void hsha_init (hsha_ctx *c) {
	static const word iv[8] = {
		0x6A09E667, 0xBB67AE85, 0x3C6EF372, 0xA54FF53A,
		0x510E527F, 0x9B05688C, 0x1F83D9AB, 0x5BE0CD19
	};
	memcpy(c->state, iv, sizeof iv);
	c->buflen = 0;
	c->total = 0;
}

static void hsha_update (hsha_ctx *c, const byte *p, word n) {
	c->total += n;
	while (n) {
		word take = 64 - c->buflen;
		if (take > n) take = n;
		memcpy(c->buf + c->buflen, p, take);
		c->buflen += take; p += take; n -= take;
		if (c->buflen == 64) { compress(c->state, c->buf); c->buflen = 0; }
	}
}

static void hsha_final (byte *out, hsha_ctx *c) {
	dword bits = c->total * 8;

	c->buf[c->buflen++] = 0x80;
	if (c->buflen > 56) {
		memset(c->buf + c->buflen, 0, 64 - c->buflen);
		compress(c->state, c->buf);
		c->buflen = 0;
	}
	memset(c->buf + c->buflen, 0, 56 - c->buflen);
	store32h((word)(bits >> 32), c->buf + 56);
	store32h((word)bits,         c->buf + 60);
	compress(c->state, c->buf);

	for (word i = 0; i < 8; i++) store32h(c->state[i], out + 4 * i);
}
#endif

void int_sha256 (struct vm *vm) {
	word out = rload(vm, 0);
	word in  = rload(vm, 1);
	word len = rload(vm, 2);

	/* validate in word units before taking the lock */
	if (len) checkrange(vm, in / 4, (word)(((dword)(in & 3u) + len + 3) / 4), VMPERM_R);
	checkrange(vm, out, 8, VMPERM_W);

	wlockmem(vm);

	hsha_ctx ctx;
	byte chunk[64], digest[32];

	hsha_init(&ctx);
	for (word done = 0; done < len; ) {
		word n = len - done < sizeof(chunk) ? len - done : sizeof(chunk);
		for (word i = 0; i < n; i++) {
			word a = in + done + i;
			chunk[i] = bread(vm, a / 4, a & 3u);
		}

		hsha_update(&ctx, chunk, n);
		done += n;
	}
	hsha_final(digest, &ctx);

	for (word i = 0; i < 8; i++)	/* big-endian words, like the VM */
		hstore(vm, out + i,
		       ((word)digest[4*i]   << 24) | ((word)digest[4*i+1] << 16) |
		       ((word)digest[4*i+2] <<  8) |  (word)digest[4*i+3]);

	rstore(vm, 0, 0);
	fwlockmem(vm);
}
