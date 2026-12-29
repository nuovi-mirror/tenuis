#include <math.h>
#include <libt/math.h>

double pow (double x, double y) { return(fppow(x, y)); }
double powf (double x, double y) { return(pow(x, y)); }
double powl (double x, double y) { return(pow(x, y)); }

double cbrt (double x) { return(fproot(x, 3.0)); }
double cbrtf (double x) { return(cbrt(x)); }
double cbrtl (double x) { return(cbrt(x)); }
