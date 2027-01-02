word sonus_raw (word *buff, word size);

bool, word sonus (word *buff, word size) {
	if (sonus_raw(buff, size) != 0) return false, 0;

	return true, size / (SONUS_RATE / 1000 * SONUS_CHANNELS);
}
