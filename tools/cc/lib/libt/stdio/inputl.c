void inputl (byte *buff, word buffsize) {
	if (buffsize == 0) return;

	byte char[1];
	word i = 0;

	while (i < buffsize - 1) {
		if (!ioread(tstdin, &char[0], 1)) break;
		if (char[0] == '\n') break;
		if (char[0] == '\r') break;

		buff[i] = char[0];
		i++;
	}


	buff[i] = '\0';
}
