bool cmpmemb (const byte *src, byte *dst, word len) {
	word words = len / sizeof(word);
	byte *d = (byte *)dst;
	const byte *s = (const byte *)src;

	bool basis = cmpmem((const word *)src, (word *)dst, words);
	if (!basis) return(false);

	word i = words * sizeof(word);
	while (i < len) {
		if (d[i] != s[i]) return(false);
		i++;
	}

	return(true);
}
