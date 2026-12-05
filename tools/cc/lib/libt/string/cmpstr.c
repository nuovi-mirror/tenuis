#include <libt/memory.h>

bool, word cmpstr (const byte *a, const byte *b) {
	word alen = lenofstr(a);
	word blen = lenofstr(b);
	word len = alen;

	if (alen > blen) len = blen;

	bool res = cmpmemb(a, b, len);

	if (!res) {
		if (alen > blen) return(false, 0);
		else if (blen > alen) return(false, 1);
		else return(false, 2);
	} else {
		if (alen > blen) return(true, 3);
		else if (blen > alen) return(true, 4);
		else return(true, 5);
	}	
}	
