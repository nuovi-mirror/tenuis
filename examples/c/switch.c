#include <libt/numbers.h>
#include <libt/stdio.h>

enum token { NUM, PLUS, MINUS, STAR, END };

word kind_of(byte c) {
	switch (c) {
	case '+': return PLUS;
	case '-': return MINUS;
	case '*': return STAR;
	case '0': case '1': case '2': case '3': case '4':
	case '5': case '6': case '7': case '8': case '9':
		return NUM;
	default:
		return END;
	}
}

/* evaluate "digit op digit op digit ..." strictly left to right */
word eval(byte *s) {
	word acc = s[0] - '0', i = 1;
	word kind;

	while (s[i] != 0) {
		kind = kind_of(s[i]);
		switch (kind) {
		case PLUS: acc += s[i + 1] - '0'; break;
		case MINUS: acc -= s[i + 1] - '0'; break;
		case STAR: acc *= s[i + 1] - '0'; break;
		default: return 0;
		}
		i += 2;
	}
	return acc;
}

void main(void) {
	byte buff[32];
	word i;

	for (i = 0; i < 8; i++) buff[i] = 0;
	wordtostr(buff, 32, eval("2+3*4-5"));
	print(tstdout, "2+3*4-5 = ");
	print(tstdout, buff);
	print(tstdout, "\n");
}
