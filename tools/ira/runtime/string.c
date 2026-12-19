#include <libt/numbers.h>

word ira__str_fromint(byte *o, word n, word v) { 
	word x;
	bool b;
	b, x = wordtostr(o, n, v);
	if (b) return(x);
	else return(0);
}

word ira__str_toint(byte *s) { 
	word x;
	bool b;
	b, x = strtoword((const byte *)s);
	if (b) return(x);
	else return(0);
}


word ira__str_fromfloat(byte *o, word n, double v, word p) {
	word x;
	bool b;
	b, x = doubletostr(o, n, v, p);
	if (b) return(x);
	else return(0);
}
