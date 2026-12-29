#include <math.h>
#include <libt/math.h>

double exp (double x) { return(__fpexp(x)); }
double expf (double x) { return(exp(x)); }
double expl (double x) { return(exp(x)); }

/* 2^k * e^(f ln 2) with k integral, so that no precision is lost in x ln 2 */
double exp2 (double x) {
	if (x != x) return(x);
	if (x >= 1024.0) return(INFINITY);
	if (x < -1075.0) return(0.0);

	signed word k = (signed word)(x + (x < 0.0 ? -0.5 : 0.5));
	double r = __fpexp((x - k) * 0.6931471805599453);

	signed word half = k / 2;
	return(r * __pow2i(half) * __pow2i(k - half));
}
double exp2f (double x) { return(exp2(x)); }
double exp2l (double x) { return(exp2(x)); }
