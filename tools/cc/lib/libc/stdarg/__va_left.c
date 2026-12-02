#include <stdarg.h>

word __va_left (va_list *ap) {
	return(ap->left);
}
