#ifndef __libc_stdarg_h_
#define __libc_stdarg_h_

struct __va_list {
	word *next;		/* the next unread argument, which is below the last one */
	word left;		/* how many there are left */
};

typedef struct __va_list va_list;

word __va_arg (va_list *ap) {
	word *p = ap->next;

	if (ap->left == 0) return(0);
	ap->next = p - 1;
	ap->left = ap->left - 1;
	return(*p);
}

word __va_left (va_list *ap) {
	return(ap->left);
}

void __va_copy (va_list *dst, va_list *src) {
	dst->next = src->next;
	dst->left = src->left;
}

#endif
