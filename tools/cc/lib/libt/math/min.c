/* NaNs are ignored unless every element is one */
double fpmin (double *a, word n) {
	double min = a[0];
	for (word i = 1; i < n; i++)
		if (a[i] < min || min != min)
			min = a[i];

	return(min);
}

dword dwmin (dword *a, word n) {
	dword min = a[0];
	for (word i = 1; i < n; i++)
		if (a[i] < min)
			min = a[i];

	return(min);
}

word wmin (word *a, word n) {
	word min = a[0];
	for (word i = 1; i < n; i++)
		if (a[i] < min)
			min = a[i];

	return(min);
}
