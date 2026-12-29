#include <libt/math.h>

double fppow (double x, double t) {
	double r = x;
	for (word i = 0; i < t; i++) r *= x;
	return(r);
}

dword dwpow (dword x, dword t) {
	dword r = x;
	for (dword i = 0; i < t; i++) r *= x;
	return(r);
}

word wpow (word x, word t) {
	word r = x;
	for (word i = 0; i < t; i++) r *= x;
	return(r);
}
