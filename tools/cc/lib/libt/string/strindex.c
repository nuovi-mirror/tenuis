byte *strindex (const byte *p, byte c) {
	while (true) {
		if (*p == (byte)c) return((byte *)p);
		if (!*p) return(null);
		p++;
	}

	/* never hit */

	return((byte *)p);
}
