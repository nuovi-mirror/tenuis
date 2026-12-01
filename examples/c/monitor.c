#include <libt/memory.h>
#include <libt/string.h>
#include <libt/numbers.h>
#include <libt/stdio.h>
#include <libt/error.h>
#include <libt/vm.h>
#include <libt/allocators/thalloc.h>
#include <libt/allocators/tsalloc.h>

#define sbbsize 32
#define ibsize 128
#define smax 128
#define memsize 128
#define funcdsize 256

#define version "In-Development"
#define interactive

#define op_nop 0
#define op_exit 1
#define op_push 2
#define op_drop 3
#define op_add 4
#define op_print 5
#define op_dup 6
#define op_swap 7
#define op_mul 8
#define op_sub 9
#define op_div 10
#define op_mod 11
#define op_term 12
#define op_noterm 13
#define op_setvar 14
#define op_getvar 15
#define op_fdefine 16
#define op_fcall 17
#define op_fend 18
#define op_aprint 19
#define op_fcallz 20
#define op_gt 21
#define op_et 22
#define op_listwords 23
#define op_readword 24
#define op_writeword 25
#define op_vmgoto 26
#define op_vmgetpc 27
#define op_vmpush 28
#define op_vmpop 29

bool stopped, compiling = false;
bool in_function = false;
bool input_pending = false;

#ifdef interactive
bool term = true;
#else
bool term = false;
#endif

struct tsalloc_allocator *stack, *cstack = null;

word funcname;
word current_func = 0;
word current_ip = 0;
word call_depth = 0;

word memory[memsize] = {0};
word *functions[funcdsize];

byte ib[ibsize];
byte *input_cursor;

byte *next_token (byte **line) {
	byte *token;

	while (**line == ' ' || **line == '\t') (*line)++;
	if (**line == '\0') return null;
	token = *line;

	while (**line != '\0' && **line != ' ' && **line != '\t')
		(*line)++;

	if (**line != '\0') {
		**line = '\0';
		(*line)++;
	}

	return token;
}

void greet (void) {
	print(tstdout, "Tenus Monitor Program, Version ");
	print(tstdout, version);
	print(tstdout, ".\n");

	print(tstdout, "Type 'h' followed by a newline to list valid words\n");
	print(tstdout, "Type 'q' followed by a newline to shut down the virtual machine\n");
}

void listwords (void) {
	print(tstdout, "h : Print this message\n");
	print(tstdout, "q : Halt the processor\n");
	print(tstdout, "i : Enter interactive / REPL mode\n");
	print(tstdout, "n : Leave interactive / REPL mode\n");
	print(tstdout, "p : Pop a number, convert it to a string and print it with a newline\n");
	print(tstdout, "a : Pop and print it, assuming it is valid ASCII\n");
	print(tstdout, "% : Pop two values and modulo, reverse order of the pop, pushing the result\n");
	print(tstdout, "- : Pop two values and subtract, reverse order of the pop, pushing the result\n");
	print(tstdout, "/ : Pop two values and divide, reverse order of the pop, pushing the result\n");
	print(tstdout, "+ : Pop two values and add, pushing the result\n");
	print(tstdout, "* : Pop two values and multiply, pushing the result\n");
	print(tstdout, "= : Pop two values and compare. Push 0 if they are equal and 1 if not\n");
	print(tstdout, "> : Pop two values and compare. Push 0 if the second is greater than the first and 1 if not\n");
	print(tstdout, ": : Pop a value and define a function under the numerical name popped\n");
	print(tstdout, "; : End a function definition, mapping all words entered to the function related\n");
	print(tstdout, "j : Pop a value and call the function of the numerical name\n");
	print(tstdout, "z : Pop two values and call the function of the numeric name of the second pop if the first equalz zero");
	print(tstdout, "v : Pop two values and store the first into the numerical heap address of the second\n");
	print(tstdout, "g : Pop a value and push the data in the numerical heap address popped\n");
	print(tstdout, "c : Duplicate the top value\n");
	print(tstdout, "s : Swap the top two values\n");
	print(tstdout, "d : Drop the top value\n");
	print(tstdout, "r : Pop a value and push the data in the VM word address\n");
	print(tstdout, "w : Pop two values and write the data at the second pop into the address of the first\n");
	print(tstdout, "l : Pop a value and jump to the VM word address specified. This WILL leave the monitor\n");
	print(tstdout, "# : Push the current VM PC onto the stack\n");
	print(tstdout, "} : Pop from the stack and push onto the VM stack. May break the monitor\n");
	print(tstdout, "{ : Pop from the VM stack and push onto the stack. May break the monitor\n");
}

word, byte *parse (byte *cmd) {
	bool n;
	word special;

	n, _ = cmpstr(cmd, "r");
	if (n) return(op_readword, cmd);

	n, _ = cmpstr(cmd, "w");
	if (n) return(op_writeword, cmd);

	n, _ = cmpstr(cmd, "l");
	if (n) return(op_vmgoto, cmd);

	n, _ = cmpstr(cmd, "#");
	if (n) return(op_vmgetpc, cmd);

	n, _ = cmpstr(cmd, "}");
	if (n) return(op_vmpush, cmd);

	n, _ = cmpstr(cmd, "{");
	if (n) return(op_vmpop, cmd);

	n, _ = cmpstr(cmd, ":");
	if (n) return(op_fdefine, cmd);

	n, _ = cmpstr(cmd, ";");
	if (n) return(op_fend, cmd);

	n, _ = cmpstr(cmd, "j");
	if (n) return(op_fcall, cmd);

	n, _ = cmpstr(cmd, "z");
	if (n) return(op_fcallz, cmd);

	n, _ = cmpstr(cmd, "v");
	if (n) return(op_setvar, cmd);

	n, _ = cmpstr(cmd, "g");
	if (n) return(op_getvar, cmd);

	n, _ = cmpstr(cmd, "h");
	if (n) return(op_listwords, cmd);

	_, special = cmpstr(cmd, "q");
	if (special == 5) return(op_exit, cmd);

	n, _ = cmpstr(cmd, "d");
	if (n) return(op_drop, cmd);

	n, _ = cmpstr(cmd, "c");
	if (n) return(op_dup, cmd);

	n, _ = cmpstr(cmd, "s");
	if (n) return(op_swap, cmd);

	n, _ = cmpstr(cmd, ">");
	if (n) return(op_gt, cmd);

	n, _ = cmpstr(cmd, "=");
	if (n) return(op_et, cmd);

	n, _ = cmpstr(cmd, "+");
	if (n) return(op_add, cmd);

	n, _ = cmpstr(cmd, "-");
	if (n) return(op_sub, cmd);

	n, _ = cmpstr(cmd, "*");
	if (n) return(op_mul, cmd);

	n, _ = cmpstr(cmd, "/");
	if (n) return(op_div, cmd);

	n, _ = cmpstr(cmd, "%");
	if (n) return(op_mod, cmd);

	n, _ = cmpstr(cmd, "i");
	if (n) return(op_term, cmd);

	n, _ = cmpstr(cmd, "n");
	if (n) return(op_noterm, cmd);

	n, _ = cmpstr(cmd, "p");
	if (n) return(op_print, cmd);

	n, _ = cmpstr(cmd, "a");
	if (n) return(op_aprint, cmd);

	return(op_push, cmd);
}


void fdefine (word func) {
	funcname = func;
	compiling = true;

	word *fptr = thalloc_alloc(funcdsize);
	functions[func] = fptr;

	setmem(fptr, op_nop, funcdsize);
}


void frecord (word func, word opcode, byte *line) {
	word n = 0;
	word i = 0;
	word *fptr = functions[func];

	while (fptr[i] != op_nop) i++;

	fptr[i] = opcode;
	i++;

	if (opcode == op_push) {
		word v;
		bool s;

		s, v = strtoword(line);
		if (!s) error(terrcode_generic, terrclass_warning, "frecord", "Failed to convert to number; sending zero");
		fptr[i] = v;
		i++;
	}

	fptr[i] = op_nop;
}


void ffinish (word func) {
	word i = 0;
	word *fptr = functions[func];

	while (fptr[i] != op_nop) i++;

	fptr[i] = op_fend;
	i++;
	fptr[i] = op_nop;

	compiling = false;
}


void execute (word opcode, byte *line) {
	word d0, d1, d2, r;
	bool b0, b1;
	byte sbb[sbbsize];

	switch (opcode) {
		case op_nop: break;
		case op_exit:
			stopped = true;
			break;
		case op_readword:
			_, d0 = tsalloc_pop(stack);
			readword(d0, &d1);
			tsalloc_push(stack, d1);
			break;
		case op_writeword:
			_, d0 = tsalloc_pop(stack);
			_, d1 = tsalloc_pop(stack);
			writeword(d0, d1);
			break;
		case op_vmgoto:
			_, d0 = tsalloc_pop(stack);
			fgoto(d0);
			break;
		case op_vmgetpc:
			readpc(&d0);
			tsalloc_push(stack, d0);
			break;
		case op_vmpush:
			_, d0 = tsalloc_pop(stack);
			vmpush(d0);
			break;
		case op_vmpop:
			vmpop(&d0);
			tsalloc_push(stack, d0);
			break;
		case op_listwords: listwords(); break;
		case op_setvar:
			_, d0 = tsalloc_pop(stack);
			_, d1 = tsalloc_pop(stack);
			memory[d1] = d0;
			break;
		case op_getvar:
			_, d0 = tsalloc_pop(stack);
			tsalloc_push(stack, memory[d0]);
			break;
		case op_fdefine:
			_, d0 = tsalloc_pop(stack);
			fdefine(d0);
			break;
		case op_push:
			b0, d0 = strtoword(line);
			if (!b0) error(terrcode_generic, terrclass_warning, "execute", "Failed to convert to number; sending zero");
			b1 = tsalloc_push(stack, d0);
			if (!b1) error(terrcode_generic, terrclass_fatal, "execute", "Failed to push value: probably OOM");
			break;
		case op_drop:
			_, _ = tsalloc_pop(stack);
			break;
		case op_dup:
			tsalloc_dup(stack);
			break;
		case op_swap:
			tsalloc_swap(stack);
			break;
		case op_gt:
			_, d0 = tsalloc_pop(stack);
			_, d1 = tsalloc_pop(stack);
			if (d1 > d0) tsalloc_push(stack, 0);
			else tsalloc_push(stack, 1);
			break;
		case op_et:
			_, d0 = tsalloc_pop(stack);
			_, d1 = tsalloc_pop(stack);
			if (d0 == d1) tsalloc_push(stack, 0);
			else tsalloc_push(stack, 1);
			break;
		case op_add:
			_, d0 = tsalloc_pop(stack);
			_, d1 = tsalloc_pop(stack);
			r = d0 + d1;
			tsalloc_push(stack, r);
			break;
		case op_sub:
			_, d0 = tsalloc_pop(stack);
			_, d1 = tsalloc_pop(stack);
			r = d1 - d0;
			tsalloc_push(stack, r);
			break;
		case op_mul:
			_, d0 = tsalloc_pop(stack);
			_, d1 = tsalloc_pop(stack);
			r = d0 * d1;
			tsalloc_push(stack, r);
			break;
		case op_div:
			_, d0 = tsalloc_pop(stack);
			_, d1 = tsalloc_pop(stack);
			r = 0;
			if (d0 != 0 || d1 != 0) r = d1 / d0;
			else error(terrcode_dividebyzero, terrclass_warning, "execute", "Divide by zero; sending zero");
			tsalloc_push(stack, r);
			break;
		case op_mod:
			_, d0 = tsalloc_pop(stack);
			_, d1 = tsalloc_pop(stack);
			r = 0;
			if (d0 != 0 || d1 != 0) r = d1 % d0;
			else error(terrcode_modulobyzero, terrclass_warning, "execute", "Modulo by zero; sending zero");
			tsalloc_push(stack, r);
			break;
		case op_print:
			_, d0 = tsalloc_pop(stack);
			wordtostr(sbb, sbbsize, d0);
			print(tstdout, sbb);
			print(tstdout, "\n");
			break;
		case op_aprint:
			_, d0 = tsalloc_pop(stack);
			iowrite(tstdout, (const byte *)&d0, 1);
			break;
		case op_term:
			greet();
			term = true;
			break;
		case op_noterm:
			term = false;
			break;
		default:
			if (term) print(tstdout, "?\n");
			break;
	}
}

void loop (void) {
	while (!stopped) {
		if (in_function) {
			word *fptr = functions[current_func];
			word opcode = fptr[current_ip];
			current_ip++;

			if (opcode == op_fend) {
				if (call_depth == 0) in_function = false;
				else {
					word func, ip;
					_, ip = tsalloc_pop(cstack);
					_, func = tsalloc_pop(cstack);
					current_func = func;
					current_ip = ip;
					call_depth--;
				}

				continue;
			}

			if (opcode == op_fcall) {
				word func;
				_, func = tsalloc_pop(stack);

				if (!tsalloc_push(cstack, current_func)) error(terrcode_generic, terrclass_fatal, "loop", "Call stack overflow");
				if (!tsalloc_push(cstack, current_ip)) error(terrcode_generic, terrclass_fatal, "loop", "Call stack overflow");
				call_depth++;
				current_func = func;
				current_ip = 0;

				continue;
			}

			if (opcode == op_fcallz) {
				word func, cond;
				_, cond = tsalloc_pop(stack);
				_, func = tsalloc_pop(stack);

				if (cond == 0) {
					if (!tsalloc_push(cstack, current_func)) error(terrcode_generic, terrclass_fatal, "loop", "Call stack overflow");
					if (!tsalloc_push(cstack, current_ip)) error(terrcode_generic, terrclass_fatal, "loop", "Call stack overflow");
					call_depth++;
					current_func = func;
					current_ip = 0;

					continue;
				}
			}

			if (opcode == op_push) {
				byte sbb[sbbsize];

				wordtostr(sbb, sbbsize, fptr[current_ip]);
				current_ip++;

				execute(opcode, sbb);
			} else execute(opcode, null);
			continue;
		}

		if (!input_pending) {
			if (term) print(tstdout, "> ");
			inputl(ib, ibsize);
			input_cursor = ib;
			input_pending = true;
		}


		byte *token = next_token(&input_cursor);

		if (token == null) {
			input_pending = false;
			continue;
		}

		word opcode;
		byte *line;
		opcode, line = parse(token);

		if (compiling) {
			if (opcode == op_fend) ffinish(funcname);
			else frecord(funcname, opcode, line);
			continue;
		}

		if (opcode == op_fcall) {
			word func;
			_, func = tsalloc_pop(stack);
			current_func = func;
			current_ip = 0;
			call_depth = 0;
			in_function = true;
			continue;
		}

		if (opcode == op_fcallz) {
			word func, cond;
			_, cond = tsalloc_pop(stack);
			_, func = tsalloc_pop(stack);
			if (cond == 0) {
				current_func = func;
				current_ip = 0;
				call_depth = 0;
				in_function = true;
			}
			continue;
		}



		execute(opcode, line);
	}

	if (term) print(tstdout, "Bye!\n");
	vmhalt();
}

void main (void) {
	stack = tsalloc_init(smax);
	cstack = tsalloc_init(smax);

	if (stack == null) error(terrcode_generic, terrclass_fatal, "main", "failed to init");
	if (cstack == null) error(terrcode_generic, terrclass_fatal, "main", "failed to init");

	if (term) greet();
	loop();
}
