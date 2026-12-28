#include <math.h>
#include <libt/math.h>

double fmin (double a, double b) {
	double w[2] = { a, b };
	return(fpmin(w, 2));
}

double fminf (double a, double b) { return(fmin(a, b)); }
double fminl (double a, double b) { return(fmin(a, b)); }
