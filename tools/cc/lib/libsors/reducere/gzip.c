#include <libsors/reducere.h>

word __le16 (const byte *p) {
	return (p[0] & 255) | ((p[1] & 255) << 8);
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
