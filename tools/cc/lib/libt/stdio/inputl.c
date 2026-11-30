void inputl (byte *buff, word buffsize) {
	if (buffsize == 0) return;

	byte ch[1];
	word i = 0;

	while (i < buffsize - 1) {
		if (!ioread(tstdin, &ch[0], 1)) break;

		if (ch[0] == '\n') break;
		if (ch[0] == '\r') break;

		if (ch[0] == 8 || ch[0] == 127) {
			if (i > 0) {
				i--;
				byte erase[] = { 8, ' ', 8 };
				iowrite(tstdout, erase, 3);
			}

			continue;
		}

		buff[i] = ch[0];
		i++;
	}


	buff[i] = '\0';
}
