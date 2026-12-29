/* false for no digits, a stray character or a value outside a word */
bool, word strtoword (const byte *ptr) {
	bool neg = false;
	word c = 0;
	dword res = 0;

	if (ptr[c] == '-') {
		neg = true;
		c++;
	}

	if (ptr[c] == '\0') return(false, 0);

	dword limit = neg ? 2147483648LL : 2147483647LL;
	while (ptr[c] != '\0') {
		if (ptr[c] < '0' || ptr[c] > '9') return(false, 0);
		res = res * 10 + (ptr[c] - '0');
		if (res > limit) return(false, 0);
		c++;
	}

	return(true, (word)(neg ? -res : res));
}
