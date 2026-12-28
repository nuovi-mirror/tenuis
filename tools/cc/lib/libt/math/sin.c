#include <libt/math.h>

double fpsine (double a) {
	double term, sum, a2;

	while (a > PI) a = a - 2.0 * PI;
	while (a < -PI) a = a + 2.0 * PI;

	term = a;
	sum = a;
	a2 = a * a;

	for (word i = 1; i < 9; i++) {
		term = -term * a2 / (double)(2 * i * (2 * i + 1));
		sum = sum + term;
	}

	return(sum);
}

dword dwsine (dword a) {
	dword term, sum, a2;

	while (a > PI) a = a - 2.0 * PI;
	while (a < -PI) a = a + 2.0 * PI;

	term = a;
	sum = a;
	a2 = a * a;

	for (word i = 1; i < 9; i++) {
		term = -term * a2 / (dword)(2 * i * (2 * i + 1));
		sum = sum + term;
	}

	return(sum);
}

word wsine (word a) {
	word term, sum, a2;

	while (a > PI) a = a - 2.0 * PI;
	while (a < -PI) a = a + 2.0 * PI;

	term = a;
	sum = a;
	a2 = a * a;

	for (word i = 1; i < 9; i++) {
		term = -term * a2 / (word)(2 * i * (2 * i + 1));
		sum = sum + term;
	}

	return(sum);
}

double fpasine (double a) {
	if (a < -1.0 || a > 1.0) return(NAN);
	if (a == 1.0) return(PI / 2.0);
	if (a == -1.0) return(-PI / 2.0);
	return(fpatan(a / fpsqrt(1.0 - a * a)));
}

dword dwasine (dword a) {
	if (a < -1 || a > 1) return(0);
	if (a == 1) return((dword)PI / 2);
	if (a == -1) return((dword)-PI / 2);
	return(dwatan(a / dwsqrt(1 - a * a)));
}

word wasine (word a) {
	if (a < -1 || a > 1) return(0);
	if (a == 1) return((word)PI / 2);
	if (a == -1) return((word)-PI / 2);
	return(watan(a / wsqrt(1 - a * a)));
}
