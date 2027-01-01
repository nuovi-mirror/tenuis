#define MAX 99999999

int main (void) {
	unsigned int i = 0, j = 1, k = 1;

	while (i < MAX) {
		j += i;
		k *= j;
		i++;
	}

	return 0;
}
