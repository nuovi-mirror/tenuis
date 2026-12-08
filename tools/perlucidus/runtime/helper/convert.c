#include <libt/numbers.h>
#include <perlucidus/include.h>

word perlucidus_convert_wordtostr(struct system *system, word a, byte *buff, word buffsize) {
	if (buff == null || system == null) return(0);

	word n;
	bool b;

	b, n = wordtostr(buff, buffsize, a);

	if (!b) return(0);
	return(n);
}

bool, word strtoword(struct system *system, const char *str) {
	if (system == null || str == null) return(false, 0);

	bool b;
	word w;

	b, w = wordtostr(str);

	if (!b) return(false, 0);
	return(true, w);
}
