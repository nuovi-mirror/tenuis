#include <math.h>
#include <libt/math.h>

double fmax (double a, double b) {
	double w[2] = { a, b };
	return(fpmax(w, 2));
}

double fmaxf (double a, double b) { return(fmax(a, b)); }
double fmaxl (double a, double b) { return(fmax(a, b)); }
