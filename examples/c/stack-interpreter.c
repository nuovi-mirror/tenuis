#include <libt/memory.h>
#include <libt/string.h>
#include <libt/numbers.h>
#include <libt/stdio.h>
#include <libt/error.h>

#define ibsize 128
#define thalloc_size 256

#include <libt/allocators/thalloc.h>
#include <libt/allocators/tsalloc.h>

#define sbbsize 32
#define smax 128
#define memsize 128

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

bool stopped = false;
bool term = false;
struct tsalloc_allocator *stack = null;
word memory[memsize] = {0};

word, byte *parse (byte *line) {
	byte *fend;
	byte *cmd = line;
	byte *aop = cmd;
	word i = 0;
	while (true) {
		fend = strindex(line, ' ');
		if (fend == null) break;
		if (aop == cmd) aop = fend + 1;
		*fend = '\0';
		line = fend + 1;
	}

	bool n;
	word special;

	n, _ = cmpstr(cmd, "v");
	if (n) return(op_setvar, aop);

	n, _ = cmpstr(cmd, "g");
	if (n) return(op_getvar, aop);

	_, special = cmpstr(cmd, "q");
	if (special == 5) return(op_exit, aop); /* same length, equal */

	n, _ = cmpstr(cmd, "d");
	if (n) return(op_drop, aop);

	n, _ = cmpstr(cmd, "c");
	if (n) return(op_dup, aop);

	n, _ = cmpstr(cmd, "s");
	if (n) return(op_swap, aop);

	n, _ = cmpstr(cmd, "+");
	if (n) return(op_add, aop);

	n, _ = cmpstr(cmd, "-");
	if (n) return(op_sub, aop);

	n, _ = cmpstr(cmd, "*");
	if (n) return(op_mul, aop);

	n, _ = cmpstr(cmd, "/");
	if (n) return(op_div, aop);

	n, _ = cmpstr(cmd, "%");
	if (n) return(op_mod, aop);

	n, _ = cmpstr(cmd, "i");
	if (n) return(op_term, aop);

	n, _ = cmpstr(cmd, "n");
	if (n) return(op_noterm, aop);

	n, _ = cmpstr(cmd, "p");
	if (n) return(op_print, aop);

	return(op_push, aop);
}

void execute (word opcode, byte *line) {
	word d0, d1, d2, d3, r;
	bool b0, b1, b2, b3;
	byte sbb[sbbsize];

	switch (opcode) {
		case op_nop: break;
		case op_exit:
			stopped = true;
			break;
		case op_setvar:
			_, d0 = tsalloc_pop(stack);
			_, d1 = tsalloc_pop(stack);
			memory[d1] = d0;
			break;

		case op_getvar:
			_, d0 = tsalloc_pop(stack);
			tsalloc_push(stack, memory[d0]);
			break;			

		case op_push:
			b0, d0 = strtoword(line);
			if (!b0) error(terrcode_generic, terrclass_fatal, "execute", "Failed to convert to word");
			b1 = tsalloc_push(stack, d0);
			if (!b1) error(terrcode_generic, terrclass_fatal, "execute", "Failed to push value");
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
			r = d1 / d0;
			tsalloc_push(stack, r);
			break;


		case op_mod:
			_, d0 = tsalloc_pop(stack);
			_, d1 = tsalloc_pop(stack);
			word r = d1 % d0;
			tsalloc_push(stack, r);
			break;

		case op_print:
			_, d0 = tsalloc_pop(stack);
			wordtostr(sbb, sbbsize, d0);
			print(tstdout, sbb);
			print(tstdout, "\n");
			break;

		case op_term:
			print(tstdout, "Hi!\n");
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
		byte ib[ibsize];
		if (term) print(tstdout, "> ");
		inputl(ib, ibsize);
		word i;
		byte *line;
		i, line = parse(ib);
		execute(i, line);
	}

	if (term) print(tstdout, "Bye!\n");
	vmhalt();
}
		

void main (void) {
	stack = tsalloc_init(smax);
	if (stack == null) error(terrcode_generic, terrclass_fatal, "main", "failed to init");

	if (term) print(tstdout, "Hi!\n");
	loop();
}
