#include <libt/math.h>

double fpsqrt (double x) {
	double ans;
	double prev;

	if (x < 0) return(0);
	if (x == 0) return(0);

	ans = x;

	while (1) {
		prev = ans;
		ans = (ans + x / ans) / 2;
		if (ans == prev) break;
	}

	return(ans);
}

dword dwsqrt (dword x) {
	dword ans;
	dword prev;

	if (x < 0) return(0);
	if (x == 0) return(0);

	ans = x;

	while (1) {
		prev = ans;
		ans = ans / 2 + (x / ans) / 2;
		if (ans >= prev) break;
	}

	return(ans);
}

word wsqrt (word x) {
	word ans;
	word prev;

	if (x < 0) return(0);
	if (x == 0) return(0);

	ans = x;

	while (1) {
		prev = ans;
		ans = ans / 2 + (x / ans) / 2;
		if (ans >= prev) break;
	}

	return(ans);
}
