#include <stdlib.h>

int atoi (const char *nptr) { return((int)strtol(nptr, (char **)NULL, 10)); }
long atol (const char *nptr) { return(strtol(nptr, (char **)NULL, 10)); }
long long atoll (const char *nptr) { return(strtoll(nptr, (char **)NULL, 10)); }
