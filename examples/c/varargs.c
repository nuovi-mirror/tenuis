#include <stdarg.h>
#include <libt/numbers.h>
#include <libt/stdio.h>
#include <libt/vm.h>

/* XXX needs ANSI support from stdarg.h; included in the ANSI compat lib */

word failures = 0;

void say (byte *s) { print(tstdout, s); }

void shownum (word v) {
	byte buff[32] = {0};

	wordtostr(buff, 32, v);
	say(buff);
}

void check (byte *name, word got, word want) {
	if (got == want) {
		say("ok   ");
		say(name);
		say("\n");
		return;
	}
	failures++;
	say("FAIL ");
	say(name);
	say(": got ");
	shownum(got);
	say(", want ");
	shownum(want);
	say("\n");
}

word sum (word first, ...) {
	va_list ap;
	word total = first;

	va_start(ap, first);
	while (va_left(ap) > 0) total += va_arg(ap);
	va_end(ap);
	return(total);
}

word argc (word first, ...) {
	va_list ap;

	va_start(ap);
	return(va_left(ap));
}

word argc0 (...) {
	va_list ap;

	va_start(ap);
	return(va_left(ap));
}

word nth (word n, ...) {
	va_list ap;
	word i, v = 0;

	va_start(ap);
	for (i = 0; i < n; i++) v = va_arg(ap);
	return(v);
}

word kinds (...) {
	va_list ap;
	byte c;
	bool b;
	byte *s;

	va_start(ap);
	c = va_arg(ap, byte);
	b = va_arg(ap, bool);
	s = va_arg(ap, byte *);
	if (c != 'x') return(1);
	if (!b) return(2);
	if (s[0] != 'h' || s[1] != 'i') return(3);
	return(0);
}

word as_byte (...) {
	va_list ap;

	va_start(ap);
	return(va_arg(ap, byte));
}

word count_strings (...) {
	va_list ap;
	byte *s;
	word n = 0;

	va_start(ap);
	while (va_left(ap) > 0) {
		s = va_arg(ap, byte *);
		if (s == null) break;
		n++;
	}
	return(n);
}


word overrun (word a, ...) {
	va_list ap;
	word x, y;

	va_start(ap);
	x = va_arg(ap);
	y = va_arg(ap);			/* none left: 0, not whatever is below */
	return(x * 1000 + y * 10 + va_left(ap));
}

word early (word flag, ...) {
	va_list ap;

	va_start(ap);
	if (flag) return(1);		/* leaves its arguments unread */
	return(va_arg(ap));
}

word vsum (va_list *ap) {
	word t = 0;

	while (va_left(ap) > 0) t += va_arg(ap);
	return(t);
}

word passon (word skip, ...) {
	va_list ap;

	va_start(ap);
	return(vsum(&ap));
}

word partial (...) {
	va_list ap;
	word a;

	va_start(ap);
	a = va_arg(ap);
	return(a * 100 + vsum(&ap));
}

word copied (...) {
	va_list ap;
	va_list cp;
	word a, b;

	va_start(ap);
	va_copy(cp, ap);
	a = vsum(&cp);
	b = vsum(&ap);			/* the original is still whole */
	return(a * 1000 + b);
}

word restart (...) {
	va_list ap;
	word a, b;

	va_start(ap);
	a = vsum(&ap);
	va_start(ap);			/* back to the start */
	b = vsum(&ap);
	return(a * 100 + b);
}

word rec (word n, ...) {		/* variadic and recursive: its own arguments survive the call */
	va_list ap;
	word mine, rest = 0;

	va_start(ap);
	mine = va_arg(ap);
	if (n > 0) rest = rec(n - 1, mine + 1, mine + 2);
	return(mine + va_arg(ap) + rest);
}

word dyn (word n, ...) {		/* variadic with a runtime sized array on the stack too */
	va_list ap;
	word buf[n];
	word i, t = 0;

	va_start(ap);
	for (i = 0; i < n; i++) buf[i] = va_arg(ap);
	for (i = 0; i < n; i++) t += buf[i];
	return(t);
}

bool, word first_and_count (...) {	/* and more than one return value */
	va_list ap;

	va_start(ap);
	return(true, va_arg(ap) * 100 + va_left(ap));
}

void out (byte *fmt, ...) {
	va_list ap;
	byte one[2] = {0, 0};
	word i = 0;

	va_start(ap);
	while (fmt[i] != 0) {
		if (fmt[i] == '%' && fmt[i + 1] != 0) {
			i++;
			switch (fmt[i]) {
				case 'd': shownum(va_arg(ap)); break;
				case 's': say(va_arg(ap, byte *)); break;
				case 'c': one[0] = va_arg(ap, byte); say(one); break;
				default: one[0] = fmt[i]; say(one);
			}
		} else {
			one[0] = fmt[i];
			say(one);
		}
		i++;
	}
}

void main (void) {
	word got, i, t = 0, flag = 0;
	bool ok;

	vmpush(48879);			/* a sentinel under everything: it must still be there at the end */

	out("%s: %d plus %d is %d, and %c is a letter\n", "printf", 20, 22, sum(20, 22), 'x');

	check("sum, one argument", sum(5), 5);
	check("sum, three arguments", sum(1, 2, 3), 6);
	check("sum, five arguments", sum(10, 11, 12, 13, 14), 60);
	check("sum, twenty arguments", sum(1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1), 20);

	check("no extras", argc(1), 0);
	check("one extra", argc(1, 2), 1);
	check("nine extras", argc(1, 2, 3, 4, 5, 6, 7, 8, 9, 10), 9);
	check("only '...': none", argc0(), 0);
	check("only '...': three", argc0(7, 8, 9), 3);

	check("order: first of three", nth(1, 10, 20, 30), 10);
	check("order: third of three", nth(3, 10, 20, 30), 30);

	check("byte, bool and pointer", kinds('x', true, "hi"), 0);
	check("cast to byte", as_byte(300), 44);
	check("null terminated list", count_strings("a", "bb", "ccc", null), 3);

	check("reading past the end", overrun(0, 7), 7000);
	check("early return, unread arguments", early(1, 5, 6, 7), 1);
	check("not early", early(0, 5, 6, 7), 5);

	check("passed on by pointer", passon(0, 1, 2, 3, 4), 10);
	check("part read, rest passed on", partial(3, 4, 5), 309);
	check("va_copy", copied(1, 2, 3), 6006);
	check("va_start again", restart(1, 2), 303);

	check("recursive", rec(3, 10, 100), 185);
	check("runtime sized array", dyn(3, 4, 5, 6), 15);
	ok, got = first_and_count(5, 6, 7);
	if (ok) flag = 1;
	check("two return values: flag", flag, 1);
	check("two return values: value", got, 502);

	for (i = 0; i < 20000; i++) t += sum(1, 2, 3) + early(1, 9, 9, 9);
	check("20000 calls in a loop", t, 140000);

	vmpop(&got);
	check("stack balanced after all of it", got, 48879);

	if (failures == 0) say("all passed\n");
	else {
		shownum(failures);
		say(" failed\n");
	}
}
