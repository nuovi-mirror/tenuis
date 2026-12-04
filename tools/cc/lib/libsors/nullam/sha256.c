/* ported from lonesha256 by BareRose 
 * (https://github.com/BareRose/lonesha256).
 * CC0, relicensed to nuovi 4+, as the rest
 * of the repo */

#include <libt/memory.h>
#include <libsors/rotatione.h>
#include <libsors/nullam.h>

const word K[64] = {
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

word gamma0 (word x) {
	return rotatione32('r', x, 7) ^ rotatione32('r', x, 18) ^ (x >> 3);
}

word gamma1 (word x) {
	return rotatione32('r', x, 17) ^ rotatione32('r', x, 19) ^ (x >> 10);
}

word load32h (const byte *y) {
	return  ((word)y[0] << 24) |
		((word)y[1] << 16) |
		((word)y[2] << 8)  |
		(word)y[3];
}

void store32h (word x, byte *y) {
	y[0] = (byte)(x >> 24);
	y[1] = (byte)(x >> 16);
	y[2] = (byte)(x >> 8);
	y[3] = (byte)x;
}

void compress(word *state, const byte *buff) {
	word S[8], W[64];
	word t0, t1, new_a, new_e;

	for (word i = 0; i < 8; i++) S[i] = state[i];
	for (word i = 0; i < 16; i++) W[i] = load32h(buff + (4 * i));
	for (word i = 16; i < 64; i++) W[i] = gamma1(W[i-2]) + W[i-7] + gamma0(W[i-15]) + W[i-16];
	for (word i = 0; i < 64; i++) {
		t0 = S[7] + (rotatione32('r', S[4], 6) ^ rotatione32('r', S[4], 11) ^ rotatione32('r', S[4], 25)) + (S[6] ^ (S[4] & (S[5] ^ S[6]))) + K[i] + W[i];
		t1 = (rotatione32('r', S[0], 2) ^ rotatione32('r', S[0], 13) ^ rotatione32('r', S[0], 22)) + (((S[0] | S[1]) & S[2]) | (S[0] & S[1]));

		new_a = t0 + t1;
		new_e = S[3] + t0;

		S[7] = S[6];
		S[6] = S[5];
		S[5] = S[4];
		S[4] = new_e;
		S[3] = S[2];
		S[2] = S[1];
		S[1] = S[0];
		S[0] = new_a;
	}

	for (word i = 0; i < 8; i++) state[i] += S[i];
}

word sha256 (byte *out, const byte *in, word len) {
	word total_len = len;
	word sha256_length_high = 0;
	word sha256_length_low = 0;
	word S[8], W[64], t0, t1, t;
	byte sha256_buf[64];

	word sha256_state[8] = {
		0x6A09E667, 0xBB67AE85, 0x3C6EF372, 0xA54FF53A,
		0x510E527F, 0x9B05688C, 0x1F83D9AB, 0x5BE0CD19
	};

	while (len >= 64) {
		compress(sha256_state, in);
		in += 64;
		len -= 64;
	}

	copymemb(in, sha256_buf, len);

	sha256_buf[len] = 0x80;
	len++;

	if (len > 56) {
		while (len < 64) { 
			sha256_buf[len] = 0;
			len++;
		}

		compress(sha256_state, sha256_buf);
		len = 0;
	}

	while (len < 56) {
		sha256_buf[len] = 0;
		len++;
	}

	sha256_length_high = total_len >> 29;
	sha256_length_low = total_len << 3;

	store32h(sha256_length_high, sha256_buf + 56);
	store32h(sha256_length_low, sha256_buf + 60);
	compress(sha256_state, sha256_buf);

	for (word i = 0; i < 8; i++) {
		store32h(sha256_state[i], out + 4*i);
	}

	return 0;
}
