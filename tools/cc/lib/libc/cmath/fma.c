#include <math.h>
#include <libt/math.h>

double fma (double a, double b, double c) { return(fpfma(a, b, c)); }
double fmaf (double a, double b, double c) { return(fma(a, b, c)); }
double fmal (double a, double b, double c) { return(fma(a, b, c)); }
