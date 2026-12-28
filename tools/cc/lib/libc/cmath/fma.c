#include <math.h>

double fma (double a, double b, double c) { return(a * b + c); }
double fmaf (double a, double b, double c) { return(fma(a, b, c)); }
double fmal (double a, double b, double c) { return(fma(a, b, c)); }

#define FP_FAST_FMA fma
#define FP_FAST_FMAF fma
#define FP_FAST_FMAL fma
