#ifndef __libt_math_h_
#define __libt_math_h_

#include <libt/memory.h>

global double __inf;
global dword __inf_bits = 0x7FF0000000000000ULL;
global word __inf_s = copymemb((byte *)&__inf_bits, (byte *)&__inf, sizeof(__inf));

#define PI 3.141592653589793
#define NAN (0.0 / 0.0)
#define INFINITY (__inf)

#define EULER 2.71828

#define LN2_HI    6.93147180369123816490e-01
#define LN2_LO    1.90821492927058770002e-10
#define LOG10_2HI 3.01029995663611771306e-01
#define LOG10_2LO 3.69423907715893078616e-13
#define INV_LN2   1.44269504088896340736
#define INV_LN10  0.43429448190325182765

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
double fpasine (double a);
dword dwsine (dword a);
dword dwsine (dword a);
word wsine (word a);
word wasine (word a);

double fpcosine (double a);
dword dwcosine (dword a);
word wcosine (word a);

double fptan (double a);
double fpatan (double a);
dword dwtan (dword a);
dword dwatan (dword a);
word wtan (word a);
word watan (word a);

double fplog (double x, double base);
dword dwlog (dword x, dword base);
word wlog (word x, word base);

double fppow (double x, double by);
dword dwpow (dword x, dword by);
word wpow (word x, word by);

#include <math/root.c>
#include <math/mean.c>
#include <math/max.c>
#include <math/min.c>
#include <math/sin.c>
#include <math/cosin.c>
#include <math/tan.c>
#include <math/log.c>
#include <math/pow.c>

#endif
