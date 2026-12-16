bool copymemb (const byte *src, byte *dst, word len) {
	if (src == null || dst == null) return(false);
	if (len < 1) return(true);

	word s = (word)src;
	word d = (word)dst;
	word i = 0;

	if ((s & 3) == (d & 3)) {
		/* head; bytes up to word boundary */
		while (i < len && ((d + i) & 3) != 0) { dst[i] = src[i]; i++; }

		/* body; whole words */
		word words = (len - i) / 4;
		copymem((const word *)(src + i), (word *)(dst + i), words);
		i += words * 4;
	}

	/* tail, or everything if the offset differs */
	while (i < len) { dst[i] = src[i]; i++; }

	return(true);
}
