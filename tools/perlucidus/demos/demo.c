#include <stdio.h>
#include <libt/string.h>
#include <perlucidus/runtime.h>

/* demo program in C using the perlucidus runtime */

int main(void) {

	/* initialize */
	struct system *system = perlucidus_init(2);
	if (system == null) { printf("init failed\n"); return(1); }

	/* allocate an object */
	struct object *a = perlucidus_alloc(system, integer, sizeof(word));
	if (a == null) { printf("allocation failed\n"); return(1); }

	/* write to the object */
	word value = 42;
	perlucidus_objwrite(a, integer, &value);

	/* read from the object */
	word result = 0;
	perlucidus_objread(a, integer, &result);

	printf("%s: %d\n", "A contains", result);

	/* we no longer use a; mark our reference to it as invalid */
	perlucidus_refdec(a);

	/* allocate another object */
	byte *str = "Hello, World!";
	byte *str2 = "Hi, World!";
	byte sdst[32];

	struct object *b = perlucidus_alloc(system, string, lenofstr(str));
	if (b == null) { printf("allocation failed\n"); return(1); }
	
	/* write to it and read from it */
	perlucidus_objwrite(b, string, str);
	perlucidus_objread(b, string, &sdst[0]);

	/* print it */
	printf("%s: %s\n", "B contains", sdst);
	
	/* request a garbage collection cycle */
	perlucidus_sweep(system);
	/* a should be free now, b should not */

	/* allocate a pointer object */
	struct object *c = perlucidus_alloc(system, reference, 0);
	if (c == null) { printf("allocation failed\n"); return(1); }

	/* set it up as a pointer */
	perlucidus_objwrite(c, reference, b);

	/* write through the pointer */
	perlucidus_objwrite(c, string, str2);

	/* read through the pointer */
	setmemb(&sdst[0], 0, 32);
	perlucidus_objread(c, string, &sdst[0]);

	/* print it */
	printf("%s: %s\n", "B contains", sdst);

	return(0);
}
