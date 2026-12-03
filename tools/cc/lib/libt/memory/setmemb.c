bool setmemb (byte *dst, byte value, word bytes) {
	byte temp[bytes];

	for (word i = 0; i < bytes; i++)
		temp[i] = value;

	return copymemb(temp, dst, bytes);
}
