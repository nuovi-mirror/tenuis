#include <libt/numbers.h>
#include <libt/stdio.h>

word table[] = {3, 1, 4, 1, 5};
word scratch[8];
byte name[] = "tenuis";
const word primes[] = {2, 3, 5, 7};

void show (word n) {
	byte buff[32] = {0};
	wordtostr(buff, 32, n);
	print(tstdout, buff);
	print(tstdout, " ");
}

word counter (void) {
	global word calls = 0;
	global word seen[] = {0, 0, 0};
	calls++;
	seen[calls % 3]++;
	return(calls);
}

word sum (word n) {
	word local[4] = {n, n + 1};
	byte tag[] = "abc";
	return(local[0] + local[1] + local[2] + tag[1]);
}

void main (void) {
	show(sizeof(table));		/* 20 */
	show(sizeof(name));		/* 7 */
	show(primes[3]);		/* 7 */
	show(sum(10));			/* 10 + 11 + 0 + 98 = 119 */
	counter();
	counter();
	show(counter());		/* 3 */
	show(calls);			/* 3, from outside counter() */
	show(seen[0]);			/* 1 */
	print(tstdout, "\n");
}
