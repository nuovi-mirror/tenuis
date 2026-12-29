#include <math.h>
#include <libt/math.h>

/* XXX uses internals of log.c from libt/math.h for log() */

double log (double x) { return(__ln(x)); }
double logf (double x) { return(log(x)); }
double logl (double x) { return(log(x)); }

double log2 (double x) { return(fplog(x, 2.0)); }
double log2f (double x) { return(log2(x); }
double log2l (double x) { return(log2(x); }

double log10 (double x) { return(fplog(x, 10.0)); }
double log10f (double x) { return(log10(x); }
double log10l (double x) { return(log10(x); }
