#include <stdio.h>

#define N 16
#define ITERATIONS 32

static volatile double A[N][N][N][N];
static volatile double B[N][N][N][N];
static volatile double C[N][N][N][N];

int main (void) {
	int i, j, l, m, k, n;

	/* initialize */
	for (i = 0; i < N; i++)
		for (j = 0; j < N; j++) 
			for (l = 0; l < N; l++)
				for (m = 0; m < N; m++) {
					A[i][j][l][m] = 1.0;
					B[i][j][l][m] = 2.0;
					C[i][j][l][m] = 3.0;
				}

	/* matrix multiplication */
	for (n = 0; n < ITERATIONS; n++)
		for (i = 0; i < N; i++)
			for (k = 0; k < N; k++)
				for (j = 0; j < N; j++)
					for (l = 0; l < N; l++)
						for (m = 0; m < N; m++)
							C[i][j][l][m] += A[i][k][l][m] * B[k][j][l][m];

	/* print result */
	printf("Matrix size: %d x %d\n", N, N);
	printf("Iterations: %d\n", ITERATIONS);
	printf("Result: %f\n", C[0][0][0][0]);

	return 0;
}

