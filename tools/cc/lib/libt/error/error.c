#include <libt/stdio.h>
#include <libt/numbers.h>
#include <libt/error.h>

void error (word code, word severity, const byte *function, const byte *msg) {
	byte codestr[6];
	byte sevstr[6];

	wordtostr(codestr, 6, code);
	wordtostr(sevstr, 6, severity);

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
		default: print(tstderr, "Unknown"); break;
	}

	print(tstderr, " error from function ");
	print(tstderr, function);
	print(tstderr, ": ");
	print(tstderr, msg);
	print(tstderr, "\n");

	if (severity == terrclass_fatal) vmhalt();
}
