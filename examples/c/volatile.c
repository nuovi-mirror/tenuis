void main (void) {
	volatile word w = 0;
	word y = 0;

	w++;
	w++;
	w++;

	y++;
	y++;
	y++;

	/* should emit 3 increments to w */
	/* should either remove y, set it to a load of 0 and
	 * an add of 3, or a load of 3 into y at start, depending
	 * on the optimization mode */

	return;
}
