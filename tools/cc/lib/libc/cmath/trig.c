#include <math.h>
#include <libt/math.h>

double sin (double x) { return(fpsine(x)); }
double sinf (double x) { return(sin(x)); }
double sinl (double x) { return(sin(x)); }

double cos (double x) { return(fpcosine(x)); }
double cosf (double x) { return(cos(x)); }
double cosl (double x) { return(cos(x)); }

double tan (double x) { return(fptan(x)); }
double tanf (double x) { return(tan(x)); }
double tanl (double x) { return(tan(x)); }

double asin (double x) { return(fpasine(x)); }
double asinf (double x) { return(asin(x)); }
double asinl (double x) { return(asin(x)); }

/* 2 atan(sqrt((1 - x) / (1 + x))), which keeps its precision near 1 */
double acos (double x) {
	if (!(x >= -1.0 && x <= 1.0)) return(NAN);
	if (x == -1.0) return(PI);
	return(2.0 * fpatan(fpsqrt((1.0 - x) / (1.0 + x))));
}
double acosf (double x) { return(acos(x)); }
double acosl (double x) { return(acos(x)); }

double atan (double x) { return(fpatan(x)); }
double atanf (double x) { return(atan(x)); }
double atanl (double x) { return(atan(x)); }

/* true for negative values, including -0 */
bool __negative (double x) {
	unsigned word *w = (unsigned word *)&x;
	return((w[0] >> 31) != 0);
}

/* the angle of the point (x, y) */
double atan2 (double y, double x) {
	if (x != x || y != y) return(NAN);

	if (y == 0.0) {
		if (!__negative(x)) return(y);
		return(__negative(y) ? -PI : PI);
	}
	if (x == 0.0) return(y > 0.0 ? PI / 2.0 : -PI / 2.0);

	/* both infinite: the diagonals */
	if (x - x != 0.0 && y - y != 0.0) {
		double d = x > 0.0 ? PI / 4.0 : 3.0 * PI / 4.0;
		return(y > 0.0 ? d : -d);
	}

	double r = fpatan(y / x);
	if (x < 0.0) r += __negative(y) ? -PI : PI;
	return(r);
}
double atan2f (double y, double x) { return(atan2(y, x)); }
double atan2l (double y, double x) { return(atan2(y, x)); }
