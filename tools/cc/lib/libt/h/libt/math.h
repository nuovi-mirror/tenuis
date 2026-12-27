#ifndef __libt_math_h_
#define __libt_math_h_

#define PI 3.14159265358979

double fpsqrt (double x);
dword dwsqrt (dword x);
word wsqrt (word x);

double fpmean (double *x, word n);
dword dwmean (dword *x, word n);
word wmean (word *x, word n);

double fpmax (double *a, word n);
dword dwmax (dword *a, word n);
word wmax (word *a, word n);

double fpmin (double *a, word n);
dword dwmin (dword *a, word n);
word wmin (word *a, word n);

double fpsine (double a);
dword dwsine (dword a);
word wsine (word a);

double fpcosine (double a);
dword dwcosine (dword a);
word wcosine (word a);

#include <math/sqrt.c>
#include <math/mean.c>
#include <math/max.c>
#include <math/min.c>
#include <math/sin.c>
#include <math/cosin.c>

#endif
