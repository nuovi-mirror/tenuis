#include <libt/numbers.h>

int ira__str_fromint(byte *o, word n, word v) { 
	word x;
	bool b;
	b, x = wordtostr(o, n, v);
	if (b) return(x);
	else return(0);
}

int ira__str_toint(byte *s) { 
	word x;
	bool b;
	b, x = strtoword((const byte *)s)
	if (b) return(x);
	else return(0);
}
