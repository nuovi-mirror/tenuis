#define MAX 99999999

void main (void) {
	unsigned word i = 0, j = 0, k = 0;

	while (i < MAX) {
		j += i;
		k *= j;
		i++;
	}

	return;
}
