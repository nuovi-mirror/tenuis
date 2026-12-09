#include <libt/numbers.h>
#include <perlucidus/include.h>

word perlucidus_convert_integer_to_string(struct system *system, word a, byte *buff, word buffsize) {
	if (buff == null || system == null) return(0);

	word n;
	bool b;

	b, n = wordtostr(buff, buffsize, a);

	if (!b) return(0);
	return(n);
}

word perlucidus_convert_string_to_integer(struct system *system, const char *str) {
	if (system == null || str == null) return(0);

	bool b;
	word w;

	b, w = strtoword(str);

	if (!b) return(0);
	return(w);
}
