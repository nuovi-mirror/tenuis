word, word sonus_raw (word *buff, word size, word mode);

bool, word sonus_push (word *buff, word size) {
	word status;

	status, _ = sonus_raw(buff, size, 1);
	if (status != 0) return(false, 0);

	return(true, size / (SONUS_RATE / 1000 * SONUS_CHANNELS));
}

bool, word sonus_drain (void) {
	word status, ms;

	status, ms = sonus_raw(null, 0, 2);
	if (status != 0) return(false, 0);

	return(true, ms);
}

bool, word sonus (word *buff, word size) {
	bool ok, drained;
	word ms;

	ok, ms = sonus_push(buff, size);
	if (!ok) return(false, 0);
	drained, _ = sonus_drain();
	if (!drained) return(false, 0);

	return(true, ms);
}
