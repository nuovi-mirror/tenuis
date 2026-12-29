/* returns the length; false and an empty string if it does not fit */
bool, word wordtostr (byte *buff, word buffsize, word n) {
	byte t[12];		/* reversed */
	word len = 0;
	bool neg = (n < 0);
	if (buffsize == 0) return(false, 0);

	do {
		word d = n % 10;
		if (d < 0) d = -d;
		t[len++] = (byte)(d + '0');
		n /= 10;
	} while (n != 0);

	if (neg) t[len++] = '-';

	if (len >= buffsize) {
		buff[0] = '\0';
		return(false, 0);
	}

	for (word i = 0; i < len; i++) buff[i] = t[len - i - 1];
	buff[len] = '\0';

	return(true, len);
}
