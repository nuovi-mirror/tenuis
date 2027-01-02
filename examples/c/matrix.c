#include <stdio.h>

#define N 128
#define ITERATIONS 12

static double A[N][N];
static double B[N][N];
static double C[N][N];

int main (void) {
	int i, j, k, n;

	/* initialize */
	for (i = 0; i < N; i++)
		for (j = 0; j < N; j++) {
			A[i][j] = 1.0;
			B[i][j] = 2.0;
			C[i][j] = 3.0;
		}

	/* matrix multiplication */
	for (n = 0; n < ITERATIONS; n++)
		for (i = 0; i < N; i++)
			for (k = 0; k < N; k++)
				for (j = 0; j < N; j++)
					C[i][j] += A[i][k] * B[k][j];

	/* print result */
	printf("Matrix size: %d x %d\n", N, N);
	printf("Iterations: %d\n", ITERATIONS);
	printf("Result: %f\n", C[0][0]);

	return 0;
}

