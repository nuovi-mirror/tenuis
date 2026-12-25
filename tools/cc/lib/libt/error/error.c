#include <libt/stdio.h>
#include <libt/numbers.h>
#include <libt/error.h>
#include <libt/exit.h>

void __error (word code, word severity, const byte *msg, const byte *func, const byte *file, word line) {
	byte codestr[6];
	byte sevstr[6];
	byte linestr[6];

	wordtostr(codestr, 6, code);
	wordtostr(sevstr, 6, severity);
	wordtostr(linestr, 6, line);

	print(tstderr, "Error: ");

	switch (severity) {
		case terrclass_fatal: print(tstderr, "Fatal: "); break;
		case terrclass_warning: print(tstderr, "Warning: "); break;
	}

	switch (code) {
		case terrcode_generic: print(tstderr, "Generic"); break;
		case terrcode_ioerr: print(tstderr, "I/O"); break;
		case terrcode_dividebyzero: print(tstderr, "Divide by zero"); break;
		case terrcode_modulobyzero: print(tstderr, "Modulo by zero"); break;
		case terrcode_declarationfail: print(tstderr, "Declaration failure"); break;
		default: print(tstderr, "Unknown"); break;
	}

	print(tstderr, "\nMessage: ");
	print(tstderr, msg);
	print(tstderr, "\n");

	print(tstderr, "Line ");
	print(tstderr, linestr);
	print(tstderr, ", Function ");
	print(tstderr, func);
	print(tstderr, ", File ");
	print(tstderr, file);
	print(tstderr, "\n");

	if (severity == terrclass_fatal) {
		struct tresult r;
		r.data = (const byte *)&code;
		r.len = sizeof(word);
		vmexitr(&r, 1);
	}
}
