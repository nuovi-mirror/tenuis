/* NaNs are ignored unless every element is one */
double fpmax (double *a, word n) {
	double max = a[0];
	for (word i = 1; i < n; i++)
		if (a[i] > max || max != max)
			max = a[i];

	return(max);
}

dword dwmax (dword *a, word n) {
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
