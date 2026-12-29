#ifndef __libc_math_h_
#define __libc_math_h_

/* XXX Tenuis float and long double just map to double, all binary64 */

#include <libt/math.h>

double fmax (double a, double b);
double fmaxf (double a, double b);
double fmaxl (double a, double b);

double fmin (double a, double b);
double fminf (double a, double b);
double fminl (double a, double b);

double fma (double a, double b, double c);
double fmaf (double a, double b, double c);
double fmal (double a, double b, double c);

double sqrt (double x);
double sqrtf (double x);
double sqrtl (double x);

double nan (const char *arg);
double nanf (const char *arg);
double nanl (const char *arg);

double log (double x);
double logf (double x);
double logl (double x);

double log2 (double x);
double log2f (double x);
double log2l (double x);

double log10 (double x);
double log10f (double x);
double log10l (double x);

#include <cmath/fmax.c>
#include <cmath/fmin.c>
#include <cmath/fma.c>
#include <cmath/sqrt.c>
#include <cmath/nan.c>
#include <cmath/log.c>

#endif
