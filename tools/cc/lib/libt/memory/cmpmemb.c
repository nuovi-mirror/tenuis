bool cmpmemb (const byte *src, byte *dst, word len) {
	if (src == null || dst == null) return(false);
	if (len == 0) return(true);

	word s = (word)src;
	word d = (word)dst;
	word i = 0;

	if ((s & 3) == (d & 3)) {
		while (i < len && ((d + i) & 3) != 0) {
			if (dst[i] != src[i]) return(false);
			i++;
		}

		word words = (len - i) / 4;
		if (!cmpmem((const word *)(src + i), (word *)(dst + i), words)) return(false);
		i += words * 4;
	}

	while (i < len) {
		if (dst[i] != src[i]) return(false);
		i++;
	}

	return(true);
}
