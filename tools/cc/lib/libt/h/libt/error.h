#ifndef __libt_error_h_
#define __libt_error_h_

#ifndef __declare_buffsize
#define __declare_buffsize 4096
#endif

#define terrcode_generic 1
#define terrcode_ioerr 2
#define terrcode_dividebyzero 3
#define terrcode_modulobyzero 4
#define terrcode_declarationfail 5

#define terrclass_fatal 1
#define terrclass_warning 2

void vmhalt (void);
void __error (word code, word class, const byte *msg, const byte *func, const byte *file, word line);

#define error(code, class, msg) \
	__error(code, class, msg, __func__, __FILE__, __LINE__); 

#define __declare1(a, b)
#define __declare2(a)
#define __declare3(a, b)
#define __declare4(a, b, c)
#define declare(a, b, c, ...)

#include <libt/stdio.h>
#include <libt/string.h>

#define __declare1(statement, message) \
	do { \
		if (!(statement)) { \
			byte buff[__declare_buffsize]; \
			appendstr(buff, "Statement \""); \
			appendstr(buff, #statement); \
			appendstr(buff, "\" is false; "); \
			appendstr(buff, message); \
			error(terrcode_declarationfail, terrclass_fatal, (const byte *)buff); \
		} \
	} while (false)

#define __declare2(statement) \
	do { \
		if (!(statement)) { \
			byte buff[__declare_buffsize]; \
			appendstr(buff, "Statement \""); \
			appendstr(buff, #statement); \
			appendstr(buff, "\" is false"); \
			error(terrcode_declarationfail, terrclass_fatal, (const byte *)buff); \
		} \
	} while (false)

#define __declare3(statement, ret) \
	do { \
		if (!(statement)) { \
			byte buff[__declare_buffsize]; \
			appendstr(buff, "Statement \""); \
			appendstr(buff, #statement); \
			appendstr(buff, "\" is false"); \
			error(ret, terrclass_fatal, (const byte *)buff); \
		} \
	} while (false)

#define __declare4(statement, ret, message) \
	do { \
		if (!(statement)) { \
			byte buff[__declare_buffsize]; \
			appendstr(buff, "Statement \""); \
			appendstr(buff, #statement); \
			appendstr(buff, "\" is false; "); \
			appendstr(buff, message); \
			error(ret, terrclass_fatal, (const byte *)buff); \
		} \
	} while (false)



#define __declares(_1, _2, name, ...) name

#define declare(...) \
	__declares(__VA_ARGS__, __declare1, __declare2)(__VA_ARGS__)


#include <error/error.c>

#endif
