#include <libt/math.h>

double fptan (double a) { return(fpsine(a) / fpcosine(a)); }
dword dwtan (dword a) { return(dwsine(a) / dwcosine(a)); }
word wtan (word a) { return(wsine(a) / wcosine(a)); }

double __fpatan_series (double x) {
	double xx = x * x;
	double term = x;
	double result = x;

	for (word i = 1; i < 100; i++) {
		term *= -xx;

		double add = term / (2.0 * i + 1.0);
		result += add;

		if (add > -1e-15 && add < 1e-15) break;
	}

	return(result);
}

dword __dwatan_series (dword x) {
	dword xx = x * x;
	dword term = x;
	dword result = x;

	for (word i = 1; i < 100; i++) {
		term *= -xx;

		dword add = term / (2.0 * i + 1.0);
		result += add;

		if (add > -1e-15 && add < 1e-15) break;
	}

	return(result);
}

word __watan_series (word x) {
	word xx = x * x;
	word term = x;
	word result = x;

	for (word i = 1; i < 100; i++) {
		term *= -xx;

		word add = term / (2.0 * i + 1.0);
		result += add;

		if (add > -1e-15 && add < 1e-15) break;
	}

	return(result);
}

double fpatan (double a) { 
	if (a > 1.0) return(PI / 2.0 - __fpatan_series(1.0 / a));
	if (a < -1.0) return(-PI / 2.0 - __fpatan_series(1.0 / a));
	if (a > 0.5) return(PI / 4.0 + __fpatan_series((a - 1.0) / (a + 1.0)));
	if (a < -0.5) return(-PI / 4.0 + __fpatan_series((a + 1.0) / (1.0 - a)));
	return(__fpatan_series(a));
}

dword dwatan (dword a) { 
	if (a > 1.0) return(PI / 2.0 - __dwatan_series(1.0 / a));
	if (a < -1.0) return(-PI / 2.0 - __dwatan_series(1.0 / a));
	if (a > 0.5) return(PI / 4.0 + __dwatan_series((a - 1.0) / (a + 1.0)));
	if (a < -0.5) return(-PI / 4.0 + __dwatan_series((a + 1.0) / (1.0 - a)));
	return(__dwatan_series(a));
}

word watan (word a) { 
	if (a > 1.0) return(PI / 2.0 - __watan_series(1.0 / a));
	if (a < -1.0) return(-PI / 2.0 - __watan_series(1.0 / a));
	if (a > 0.5) return(PI / 4.0 + __watan_series((a - 1.0) / (a + 1.0)));
	if (a < -0.5) return(-PI / 4.0 + __watan_series((a + 1.0) / (1.0 - a)));
	return(__watan_series(a));
}
