#include <libsors/reducere.h>

word __le16 (const byte *p) {
	return (p[0] & 255) | ((p[1] & 255) << 8);
}

word __le32 (const byte *p) {
	return __le16(p) | (__le16(p + 2) << 16);
}

word gzipheader (const byte *in, word len) {
	if (len < 10) return REDUCERE_TRUNCATED;
	if ((in[0] & 255) != 0x1f || (in[1] & 255) != 0x8b) return REDUCERE_BADHEADER;

	word flags = in[3] & 255;
	if ((in[2] & 255) != 8 || (flags & 0xe0)) return REDUCERE_BADHEADER;

	word pos = 10;

	if (flags & 4) {	/* FEXTRA */
		if (len - pos < 2) return REDUCERE_TRUNCATED;
		word extra = __le16(in + pos);
		pos += 2;
		if (len - pos < extra) return REDUCERE_TRUNCATED;
		pos += extra;
	}

	/* FNAME then FCOMMENT, each ending in a zero byte */
	for (word flag = 8; flag <= 16; flag <<= 1) {
		if (!(flags & flag)) continue;
		while (pos < len && in[pos] != 0) pos++;
		if (pos >= len) return REDUCERE_TRUNCATED;
		pos++;
	}

	if (flags & 2) {	/* FHCRC */
		if (len - pos < 2) return REDUCERE_TRUNCATED;
		if (__le16(in + pos) != (crc32(0, in, pos) & 0xffff))
			return REDUCERE_BADCHECK;
		pos += 2;
	}

	return pos;
}

word gunzip (byte *out, word outsize, const byte *in, word inlen, word *outlen) {
	word pos = 0;
	*outlen = 0;

	do {
		word head = gzipheader(in + pos, inlen - pos);
		if (head < 0) return head;
		pos += head;

		word n, used;
		byte *start = out + *outlen;
		word r = inflate(start, outsize - *outlen, in + pos, inlen - pos,
				&n, &used);
		*outlen += n;
		if (r != REDUCERE_OK) return r;
		pos += used;

		if (inlen - pos < 8) return REDUCERE_TRUNCATED;
		if (__le32(in + pos) != crc32(0, start, n) || __le32(in + pos + 4) != n)
			return REDUCERE_BADCHECK;
		pos += 8;
	} while (pos < inlen);

	return REDUCERE_OK;
}
