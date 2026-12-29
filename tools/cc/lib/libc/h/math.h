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

double sin (double x);
double sinf (double x);
double sinl (double x);

double cos (double x);
double cosf (double x);
double cosl (double x);

double tan (double x);
double tanf (double x);
double tanl (double x);

double asin (double x);
double asinf (double x);
double asinl (double x);

double acos (double x);
double acosf (double x);
double acosl (double x);

double atan (double x);
double atanf (double x);
double atanl (double x);

double atan2 (double x, double y);
double atan2f (double x, double y);
double atan2l (double x, double y);

double exp (double x);
double expf (double x);
double expl (double x);

double exp2 (double x);
double exp2f (double x);
double exp2l (double x);

double pow (double x, double y);
double powf (double x, double y);
double powl (double x, double y);

double cbrt (double x);
double cbrtf (double x);
double cbrtl (double x);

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
#include <cmath/trig.c>
#include <cmath/exp.c>
#include <cmath/pow.c>

#endif
