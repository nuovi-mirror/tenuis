double fpmax (double *a, word n) {
	double max = a[0];
	for (word i = 1; i < n; i++)
		if (a[i] > max)
			max = a[i];

	return(max);
}

dword dwpmax (dword *a, word n) {
	dword max = a[0];
	for (word i = 1; i < n; i++)
		if (a[i] > max)
			max = a[i];

	return(max);
}

word wmax (word *a, word n) {
	word max = a[0];
	for (word i = 1; i < n; i++)
		if (a[i] > max)
			max = a[i];

	return(max);
}
