#include <stdarg.h>

void __va_copy (va_list *dst, va_list *src) {
	dst->next = src->next;
	dst->left = src->left;
}
