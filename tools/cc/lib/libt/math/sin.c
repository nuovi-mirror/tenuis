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

dword dwpsine (dword a) {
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
