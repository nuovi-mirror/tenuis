bool setmem (word *dst, word value, word words) {
	for (word i = 0; i < words; i++)
		dst[i] = value;

	return(true);
}
