#include <libt/memory.h>
#include <libt/numbers.h>
#include <stdarg.h>

void fmtput(byte *buff, word size, word *i, word *t, byte c) {
	if (*i < size - 1) {
		buff[*i] = c;
		(*i)++;
	}

	(*t)++;
}

word, word fmtvprint(bool b, word stream, byte *out, word buffsize, const byte *fmt, va_list *args) {
	if (fmt == null) return(0, 0);
	if (!b && buffsize == 0) return(0, 0);
	if (!b && out == null) return(0, 0);

	if (b) buffsize = 4096;

	byte buff[buffsize];
	byte num[32];

	word i = 0;
	word t = 0;

	const byte *p = fmt;

	while (*p) {
		if (*p != '%') {
			fmtput(buff, buffsize, &i, &t, *p);
			p++;
			continue;
 		}

		p++;

		switch (*p) {
			case '%':
				fmtput(buff, buffsize, &i, &t, '%');
				break;

			case 'c': {
				byte c = (byte)va_arg(*args, int);
				fmtput(buff, buffsize, &i, &t, c);
				break;
			}

			case 's': {
				const byte *s = va_arg(*args, const byte *);
				if (s == null) s = "(null)";

 				while (*s) {
					fmtput(buff, buffsize, &i, &t, *s);
					s++;
				}

				break;
			}

			case 'd':
			case 'i': {
				int value = va_arg(*args, int);
				word magnitude;

				if (value < 0) {
					fmtput(buff, buffsize, &i, &t, '-');
					magnitude = (word)(-(value + 1)) + 1;
				} else magnitude = (word)value;

				bool ok;
				word n;

				ok, n = wordtostr(num, sizeof(num), magnitude);

				if (ok)
					for (word j = 0; j < n; j++) fmtput(buff, buffsize, &i, &t, num[j]);

				break;
			}

			case 'u': {
				word value = va_arg(*args, unsigned int);

				bool ok;
				word n;

				ok, n = wordtostr(num, sizeof(num), value);

				if (ok)
					for (word j = 0; j < n; j++) fmtput(buff, buffsize, &i, &t, num[j]);

				break;
			}

			default:
				fmtput(buff, buffsize, &i, &t, '%');

				if (*p)
					fmtput(buff, buffsize, &i, &t, *p);

				break;
		}

		if (*p) p++;
	}

	buff[i] = '\0';
	if (b) print(stream, buff);
	else copymemb(buff, out, i + 1);
	return(i, t);
}

word, word fmtprint(bool b, word stream, byte *out, word buffsize, const byte *fmt, ...) { 
	va_list args;
	va_start(args, fmt);

	word written, required;
	written, required = fmtvprint(b, stream, out, buffsize, fmt, &args);

	va_end(args);
	return(written, required);
}
