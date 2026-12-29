double fpmean (double *x, word n) {
	double s = 0.0;
	for (word i = 0; i < n; i++) s += x[i];
	return(s / (double)n);
}

/* The integer means round toward zero and cannot overflow: the sum is
 * kept as q*n + r. They return 0 for n <= 0. */
dword dwmean (dword *x, word n) {
	if (n <= 0) return(0);

	dword d = (dword)n;
	dword q = 0;
	dword r = 0;
	for (word i = 0; i < n; i++) {
		q += x[i] / d;
		r += x[i] % d;
		if (r >= d) { q++; r -= d; }
		if (r <= -d) { q--; r += d; }
	}

	if (q > 0 && r < 0) q--;
	if (q < 0 && r > 0) q++;

	return(q);
}

word wmean (word *x, word n) {
	if (n <= 0) return(0);

	dword s = 0;	/* 2^31 words cannot overflow this */
	for (word i = 0; i < n; i++) s += __sext(x[i]);
	return((word)(s / (dword)n));
}
