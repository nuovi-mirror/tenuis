#ifndef __libc_stdarg_h_
#define __libc_stdarg_h_

struct __va_list {
	word *next;		/* the next unread argument, which is below the last one */
	word left;		/* how many there are left */
};

typedef struct __va_list va_list;

word __va_arg (va_list *ap);
void __va_copy (va_list *dst, va_list *src);
word __va_left (va_list *ap);

#include <stdarg/__va_arg.c>
#include <stdarg/__va_left.c>
#include <stdarg/__va_copy.c>


#endif
