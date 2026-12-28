#include <stdio.h>
#include <math.h>

double
main(void) {
	printf("%f\n", fmax(1.3, 8.2));
	printf("%f\n", fmin(1.3, 8.2));
	printf("%f\n", sqrt(4.3));
	
	printf("%f\n", NAN);

	return 0;
}
