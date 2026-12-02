#include <stdarg.h>

word __va_arg (va_list *ap) {
	word *p = ap->next;

	if (ap->left == 0) return(0);
	ap->next = p - 1;
	ap->left = ap->left - 1;
	return(*p);
}
