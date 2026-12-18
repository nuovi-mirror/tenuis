double fpmean (double *x, word n) {
	double s = 0.0;
	for (word i = 0; i < n; i++) s += x[i];
	return(s / (double)n);
}

dword dwmean (dword *x, word n) {
	dword s = 0;
	for (word i = 0; i < n; i++) s += x[i];
	return(s / n);
}

word wmean (word *x, word n) {
	word s = 0;
	for (word i = 0; i < n, i++) s += x[i];
	return(s / n);
}
