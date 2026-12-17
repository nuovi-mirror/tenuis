#include <libt/stdio.h>
#include <libt/numbers.h>
#include <libt/string.h>
#include <libt/error.h>
#include <libt/vfs.h>
#include "iracc.h"

void out(byte *s) { print(tstdout, s); }

void num(word n) {
	byte b[16];
	wordtostr(b, 16, n);
	out(b);
}

void fail(byte *msg) {
	byte b[16];
	wordtostr(b, 16, line);
	print(tstderr, "\niracc: "); print(tstderr, mods[cur].name);
	print(tstderr, ":"); print(tstderr, b);
	print(tstderr, ": "); print(tstderr, msg);
	print(tstderr, " near '"); print(tstderr, text); print(tstderr, "'\n");
	vmhalt();
}

/* lexer */

bool is(byte *s) {
	bool eq;
	word why;
	if (tk == T_STR) return false;
	eq, why = cmpstr(text, s);
	return eq && why == 5;
}

bool same(byte *a, byte *b) {
	bool eq;
	word why;
	eq, why = cmpstr(a, b);
	return eq && why == 5;
}

byte at(word i) { if (i < len) return src[i]; return (byte)0; }

/* the first character that is not blank, from the current position */
byte nextch(void) {
	word i = pos;
	while (at(i) == ' ' || at(i) == '\t') i++;
	return at(i);
}

bool alpha(byte c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
bool digit(byte c) { return c >= '0' && c <= '9'; }

void put(word *n) {
	if (*n >= 255) fail("token too long");
	text[*n] = src[pos];
	*n += 1;
	pos++;
}

void next(void) {
	word n = 0;
	byte c;

	for (;;) {
		c = at(pos);
		if (c == ' ' || c == '\t' || c == '\r') pos++;
		else if (c == '/' && at(pos + 1) == '/') {
			while (pos < len && at(pos) != '\n') pos++;
		} else if (c == '\n') {
			line++; pos++;
			if (semi) {		/* Go-style automatic semicolon */
				semi = false; tk = T_OP;
				text[0] = (byte)';'; text[1] = (byte)0;
				return;
			}
		} else break;
	}

	if (pos >= len) {
		tk = T_EOF; text[0] = (byte)0;
		if (semi) { semi = false; tk = T_OP; text[0] = (byte)';'; text[1] = (byte)0; }
		return;
	}

	if (alpha(c)) {
		tk = T_ID;
		while (alpha(at(pos)) || digit(at(pos)) || (at(pos) == '.' && alpha(at(pos + 1)))) put(&n);
	} else if (digit(c)) {
		tk = T_NUM;
		while (digit(at(pos))) put(&n);
	} else if (c == '\'') {		/* character constant: becomes a number */
		word v;
		tk = T_NUM; pos++;
		v = (word)at(pos); pos++;
		if (v == '\\') {
			c = at(pos); pos++;
			if (c == 'n') v = 10;
			else if (c == 't') v = 9;
			else if (c == 'r') v = 13;
			else if (c == '0') v = 0;
			else v = (word)c;
		}
		if (at(pos) != '\'') fail("bad character constant");
		pos++;
		wordtostr(text, 256, v);
		n = lenofstr(text);
	} else if (c == '"') {		/* kept raw: the IR uses the same escapes */
		tk = T_STR; pos++;
		while (at(pos) != '"') {
			if (pos >= len || at(pos) == '\n') fail("unterminated string");
			if (at(pos) == '\\') put(&n);
			put(&n);
		}
		pos++;
	} else {
		byte d = at(pos + 1);
		tk = T_OP;
		put(&n);
		if ((d == '=' && (c == ':' || c == '=' || c == '!' || c == '<' || c == '>' || c == '+' || c == '-'))
		    || (d == c && (c == '&' || c == '|' || c == '+' || c == '-')))
			put(&n);
	}
	text[n] = (byte)0;
	semi = tk != T_OP || is(")") || is("]") || is("}") || is("++") || is("--");
	if (is("return") || is("break") || is("continue")) semi = true;
}

bool accept(byte *s) { if (!is(s)) return false; next(); return true; }
void expect(byte *s) { if (!accept(s)) { print(tstderr, "\niracc: expected "); print(tstderr, s); fail("syntax error"); } }

/* emitting IR */

byte *irname(word t) {
	if (t == Y_WPTR) return "Word Pointer";
	if (t == Y_BPTR) return "Byte Pointer";
	return "Word";
}

bool isptr(word t) { return t == Y_WPTR || t == Y_BPTR; }

word mkvar(word t) {
	word v = nvars++;
	if (v >= 32768) fail("too many variables");
	vt[v] = (byte)t;
	return v;
}

/* null is not a variable: it is printed as the IR's Null */
void var(word v) {
	if (vt[v] == Y_NULL) { out("Null"); return; }
	out("v"); num(v);
}

word newvar(word t) {
	word v = mkvar(t);
	out("\tDefine "); out(irname(t)); out(" "); var(v); out("\n");
	return v;
}

/* a Byte temporary, only for loads and stores */
word bytevar(void) {
	word v = mkvar(Y_INT);
	out("\tDefine Byte "); var(v); out("\n");
	return v;
}
word newlabel(void) { return nlabels++; }
void label(word l) { out(".G"); num(l); out(":\n"); }
void jump(word l) { out("\tGoto .G"); num(l); out("\n"); }
void jumpif(word l, word a, byte *cmp, word b) { out("\tGoto .G"); num(l); out(" If "); var(a); out(" "); out(cmp); out(" "); var(b); out("\n"); }
void jumpzero(word l, word a, byte *cmp) { out("\tGoto .G"); num(l); out(" If "); var(a); out(" "); out(cmp); out(vt[a] == Y_INT ? " 0\n" : " Null\n"); }
void set(word d, word n) { out("\tMove "); num(n); out(" -> "); var(d); out("\n"); }
void move(word d, word s) { out("\tMove "); var(s); out(" -> "); var(d); out("\n"); }

/* symbols */

word lookup(byte *name) {
	word i = nsyms;
	while (i > 0) { i--; if (same(syms[i].name, name)) return i; }
	fail("undeclared variable");
	return 0;
}

void declare(byte *name, word id, word type, word kind) {
	if (nsyms >= 256 || lenofstr(name) > 31) fail("too many or too long names");
	copystr(name, syms[nsyms].name);
	syms[nsyms].id = id;
	syms[nsyms].type = (byte)type;
	syms[nsyms++].kind = (byte)kind;
}

bool addrtaken(byte *name) {
	word i, j, k;
	for (i = pos; i < len; i++) {
		if (src[i] != '&') continue;
		if (at(i + 1) == '&') { i++; continue; }	/* && is not an address */
		j = i + 1;
		while (at(j) == ' ' || at(j) == '\t') j++;
		for (k = 0; name[k] != 0 && at(j + k) == name[k]; k++) ;
		if (name[k] == 0 && !alpha(at(j + k)) && !digit(at(j + k))) return true;
	}
	return false;
}

word coerce(word e, word t) {
	if (vt[e] == t) return e;
	if (vt[e] == Y_NULL && isptr(t)) return e;
	fail("type mismatch");
	return 0;
}

word number(byte *s) {
	word n = 0, i = 0;
	while (digit(s[i])) { n = n * 10 + ((word)s[i] - 48); i++; }
	return n;
}

struct fun *findfun(byte *name) {
	word i;
	for (i = 0; i < nfuns; i++) if (same(funs[i].name, name)) return &funs[i];
	return null;
}

/* memory stuff */

/* the address of element i of the pointer or array a */
word index(word a) {
	word i, d;
	if (!isptr(vt[a])) fail("cannot index an int");
	expect("[");
	i = coerce(expr(1), Y_INT);
	expect("]");
	d = newvar(vt[a]);
	out("\tOffset "); var(a); out(" By "); var(i); out(" -> "); var(d); out("\n");
	return d;
}

/* the value at address a; bytes are widened to int */
word load(word a) {
	word t, d;
	if (vt[a] == Y_BPTR) {
		t = bytevar();
		out("\tLoad "); var(a); out(" -> "); var(t); out("\n");
		d = newvar(Y_INT);
		out("\tConvert "); var(t); out(" Into Word -> "); var(d); out("\n");
		return d;
	}
	d = newvar(Y_INT);
	out("\tLoad "); var(a); out(" -> "); var(d); out("\n");
	return d;
}

void store(word a, word v) {
	word t;
	if (vt[a] == Y_BPTR) {
		t = bytevar();
		out("\tConvert "); var(v); out(" Into Byte -> "); var(t); out("\n");
		v = t;
	}
	out("\tStore "); var(v); out(" Into "); var(a); out("\n");
}

/* the value of a variable; an array is a pointer to its first element */
word rvalue(word s) {
	if (syms[s].kind == K_MEM) return load(syms[s].id);
	return syms[s].id;
}

/* expressions */

/* call of f, current token is "("; the result goes to *d if wanted */
word call(struct fun *f, bool wanted) {
	word args[8];
	word n = 0, i, d = 0;
	if (f == null) fail("unknown function (declare it before use)");
	expect("(");
	while (!is(")")) {
		if (n >= 8) fail("too many arguments");
		args[n++] = expr(1);
		if (!accept(",")) break;
	}
	expect(")");
	if (n != f->nparams) fail("wrong number of arguments");
	for (i = 0; i < n; i++) args[i] = coerce(args[i], (word)f->ptypes[i]);
	if (wanted) { if (!f->ret) fail("function has no result"); d = newvar((word)f->rtype); }
	out("\tCall Function ira_"); out(f->name); out(" (");
	/* a call with no arguments is "()", not "(None)" */
	for (i = 0; i < n; i++) { if (i) out(", "); var(args[i]); }
	out(")");
	if (wanted) { out(" -> "); var(d); }
	else if (f->ret) out(" -> _");
	out("\n");
	return d;
}

/* "&" was just accepted: &x, &a[i], or &a (the same as a) */
word addrof(void) {
	byte name[256];
	word s;
	if (tk != T_ID) fail("cannot take the address of this");
	copystr(text, name);
	next();
	s = lookup(name);
	if (is("[")) return index(rvalue(s));
	if (syms[s].kind == K_MEM || syms[s].kind == K_ARR) return syms[s].id;
	fail("cannot take the address of this variable");
	return 0;
}

word atom(void) {
	word d, s;
	byte name[256];

	if (tk == T_NUM) {
		d = newvar(Y_INT);
		out("\tMove "); out(text); out(" -> "); var(d); out("\n");
		next();
		return d;
	}
	if (tk == T_STR) {
		d = newvar(Y_BPTR);
		out("\t\""); out(text); out("\\0\" -> "); var(d); out("\n");
		next();
		return d;
	}
	if (accept("(")) { d = expr(1); expect(")"); return d; }
	if (tk != T_ID) fail("expected an expression");
	if (is("null")) { next(); return mkvar(Y_NULL); }
	copystr(text, name);
	next();
	if (is("(")) return call(findfun(name), true);
	s = lookup(name);
	return rvalue(s);
}

word primary(void) {
	word d, a, l;

	if (accept("-")) {
		a = coerce(primary(), Y_INT); d = newvar(Y_INT);
		out("\tNegate "); var(a); out(" -> "); var(d); out("\n");
		return d;
	}
	if (accept("!")) {
		a = primary(); d = newvar(Y_INT); l = newlabel();
		set(d, 1); jumpzero(l, a, "=="); set(d, 0); label(l);
		return d;
	}
	if (accept("*")) {
		a = primary();
		if (!isptr(vt[a])) fail("cannot dereference an int");
		return load(a);
	}
	if (accept("&")) return addrof();
	a = atom();
	if (is("[")) return load(index(a));
	return a;
}

word prec(void) {
	if (is("||")) return 1;
	if (is("&&")) return 2;
	if (is("==") || is("!=") || is("<") || is("<=") || is(">") || is(">=")) return 3;
	if (is("+") || is("-")) return 4;
	if (is("*") || is("/") || is("%")) return 5;
	return 0;
}

void binop(byte *op, word a, word b, word d) {
	if (same(op, "+")) { out("\tAdd "); var(a); out(", "); var(b); }
	else if (same(op, "-")) { out("\tSubtract "); var(b); out(" From "); var(a); }
	else if (same(op, "*")) { out("\tMultiply "); var(a); out(", "); var(b); }
	else if (same(op, "/")) { out("\tDivide "); var(a); out(" By "); var(b); }
	else { out("\tModulo "); var(a); out(" By "); var(b); }
	out(" -> "); var(d); out("\n");
}

/* d = a op b for ints, or pointer +- int (the IR scales by the element size) */
void arith(byte *op, word a, word b, word d) {
	word t;
	if (vt[a] == Y_INT && vt[b] == Y_INT) { binop(op, a, b, d); return; }
	if (isptr(vt[a]) && vt[b] == Y_INT && (same(op, "+") || same(op, "-"))) {
		if (same(op, "-")) {
			t = newvar(Y_INT);
			out("\tNegate "); var(b); out(" -> "); var(t); out("\n");
			b = t;
		}
		out("\tOffset "); var(a); out(" By "); var(b); out(" -> "); var(d); out("\n");
		return;
	}
	fail("bad operand types");
}

/* ints compare with ints, pointers with pointers of their own kind or null */
void compare(word d, word l, byte *op, word a, word b) {
	word t;
	if (vt[a] == Y_NULL && vt[b] != Y_NULL) {	/* null goes on the right */
		if (!same(op, "==") && !same(op, "!=")) fail("bad comparison");
		t = a; a = b; b = t;
	}
	if (vt[a] == Y_INT || vt[b] == Y_INT) {
		if (vt[a] != vt[b]) fail("cannot compare an int and a pointer");
	} else if (vt[a] != vt[b] && vt[b] != Y_NULL) fail("cannot compare these pointers");
	set(d, 1); jumpif(l, a, op, b); set(d, 0); label(l);
}

word expr(word minprec) {
	word a = primary(), b, d, p, l;
	byte op[4];

	for (p = prec(); p >= minprec; p = prec()) {
		copystr(text, op);
		next();
		d = newvar((p == 4 && isptr(vt[a])) ? (word)vt[a] : Y_INT);
		l = newlabel();
		if (p <= 2) {			/* short circuit */
			set(d, 2 - p);	/* || starts at 1, && at 0 */
			jumpzero(l, a, p == 1 ? "!=" : "==");
			b = expr(p + 1);
			jumpzero(l, b, p == 1 ? "!=" : "==");
			set(d, p - 1);
			label(l);
		} else {
			b = expr(p + 1);
			if (p == 3) compare(d, l, op, a, b);
			else if (p == 4 && same(op, "+") && vt[a] == Y_INT && isptr(vt[b])) {
				d = newvar((word)vt[b]);	/* int + pointer */
				arith(op, b, a, d);
			} else arith(op, a, b, d);
		}
		a = d;
	}
	return a;
}

/* statements */

/* a new variable of type t, set from e (or zero if !init) */
void define(byte *name, word t, word e, bool init) {
	word v;
	if (t == Y_INT && addrtaken(name)) {	/* a memory cell, so that &name works */
		v = newvar(Y_WPTR);
		out("\tAllocate Words 1 Aligned Word -> "); var(v); out("\n");
		out("\tStore ");
		if (init) var(e); else out("0");
		out(" Into "); var(v); out("\n");
		declare(name, v, Y_INT, K_MEM);
		return;
	}
	v = newvar(t);
	if (init) move(v, e);
	else if (t == Y_INT) set(v, 0);
	else { out("\tMove Null -> "); var(v); out("\n"); }
	declare(name, v, t, K_REG);
}

/* int, *int or *byte */
word ptype(void) {
	if (accept("*")) {
		if (accept("int")) return Y_WPTR;
		if (accept("byte")) return Y_BPTR;
		fail("expected int or byte after *");
	}
	if (is("byte")) fail("byte is only used as *byte or [N]byte; use int for a character");
	expect("int");
	return Y_INT;
}

/* clear the n elements of the array a: Allocate does not */
void zero(word a, word n) {
	word top = newlabel(), end = newlabel();
	word i = newvar(Y_INT), p = newvar((word)vt[a]);
	set(i, 0);
	label(top);
	out("\tGoto .G"); num(end); out(" If "); var(i); out(" >= "); num(n); out("\n");
	out("\tOffset "); var(a); out(" By "); var(i); out(" -> "); var(p); out("\n");
	out("\tStore 0 Into "); var(p); out("\n");
	out("\tAdd "); var(i); out(", 1 -> "); var(i); out("\n");
	jump(top);
	label(end);
}

/* the target of an assignment: x, *p or a[i]; sets lvk, lvv and lvt.
 * For L_REG lvv is the variable; for L_MEM it is the address. */
void target(void) {
	byte name[256];
	word s, a;

	if (accept("*")) {
		a = primary();
		if (!isptr(vt[a])) fail("cannot dereference an int");
		lvk = L_MEM; lvv = a; lvt = vt[a];
		return;
	}
	if (tk != T_ID) fail("expected a statement");
	copystr(text, name);
	next();
	s = lookup(name);
	if (is("[")) {
		a = index(rvalue(s));
		lvk = L_MEM; lvv = a; lvt = vt[a];
	} else if (syms[s].kind == K_ARR) fail("cannot assign to an array");
	else if (syms[s].kind == K_MEM) { lvk = L_MEM; lvv = syms[s].id; lvt = Y_WPTR; }
	else { lvk = L_REG; lvv = syms[s].id; lvt = syms[s].type; }
}

/* assignment, declaration, x++ or call: the statements allowed in a for header */
void simple(void) {
	byte name[256];
	byte op[4];
	word e, cur, r;
	byte c;

	if (tk == T_ID) {
		c = nextch();
		if (c == '(') {
			copystr(text, name);
			next();
			call(findfun(name), false);
			return;
		}
		if (c == ':') {
			copystr(text, name);
			next();
			expect(":=");
			e = expr(1);
			if (vt[e] == Y_NULL) fail("cannot infer the type of null");
			define(name, vt[e], e, true);
			return;
		}
	}
	target();
	if (accept("=")) {
		e = expr(1);
		if (lvk == L_REG) move(lvv, coerce(e, lvt));
		else store(lvv, coerce(e, Y_INT));
		return;
	}
	if (is("++") || is("--")) {
		op[0] = text[0]; op[1] = (byte)0;
		next();
		e = newvar(Y_INT); set(e, 1);
	} else if (is("+=") || is("-=")) {
		op[0] = text[0]; op[1] = (byte)0;
		next();
		e = expr(1);
	} else fail("expected := = ++ -- += or -=");

	if (lvk == L_REG && lvt == Y_INT) {
		binop(op, lvv, coerce(e, Y_INT), lvv);
		return;
	}
	cur = lvk == L_REG ? lvv : load(lvv);
	r = newvar(lvk == L_REG ? lvt : Y_INT);
	arith(op, cur, e, r);
	if (lvk == L_REG) move(lvv, r); else store(lvv, r);
}

/* true if the token after the current identifier is := or = */
bool assigns(void) {
	word i = pos;
	if (tk != T_ID) return false;
	while (at(i) == ' ' || at(i) == '\t') i++;
	if (at(i) == ':') return true;
	return at(i) == '=' && at(i + 1) != '=';
}

void forstmt(void) {
	word top = newlabel(), body = newlabel(), post = newlabel(), end = newlabel();
	word mark = nsyms, c;
	bool clauses = false;

	if (assigns()) { simple(); clauses = true; expect(";"); }
	else if (accept(";")) clauses = true;

	label(top);
	if (!is("{") && !is(";")) { c = expr(1); jumpzero(end, c, "=="); }

	if (clauses) {
		/* one pass, so the post statement is emitted first and jumped over */
		expect(";");
		jump(body);
		label(post);
		if (!is("{")) simple();
		jump(top);
		label(body);
		block(end, post);
		jump(post);
	} else {
		block(end, top);
		jump(top);
	}
	label(end);
	nsyms = mark;
}

void statement(word brk, word cont) {
	word c, other, end;

	if (accept("var")) {
		byte name[256];
		word v, e, t, n;
		bool typed = false;
		copystr(text, name); next();
		if (accept("[")) {		/* var a [N]int  or  [N]byte */
			if (tk != T_NUM) fail("the size of an array must be a number");
			n = number(text);
			next();
			expect("]");
			if (accept("int")) t = Y_WPTR;
			else if (accept("byte")) t = Y_BPTR;
			else { fail("the elements of an array are int or byte"); t = 0; }
			if (n < 1) fail("bad array size");
			if (is("=")) fail("arrays cannot have an initializer");
			v = newvar(t);
			out("\tAllocate "); out(t == Y_BPTR ? "Bytes " : "Words "); num(n);
			out(" Aligned Word -> "); var(v); out("\n");
			zero(v, n);
			declare(name, v, t, K_ARR);
		} else {
			t = Y_INT;
			if (is("int") || is("byte") || is("*")) { t = ptype(); typed = true; }
			if (accept("=")) {
				e = expr(1);
				if (!typed) t = vt[e];
				if (t == Y_NULL) fail("cannot infer the type of null");
				define(name, t, coerce(e, t), true);
			} else define(name, t, 0, false);
		}
	} else if (accept("if")) {
		c = expr(1);
		other = newlabel(); end = newlabel();
		jumpzero(other, c, "==");
		block(brk, cont);
		jump(end);
		label(other);
		if (accept("else")) {
			if (is("if")) { statement(brk, cont); label(end); return; }
			block(brk, cont);
		}
		label(end);
	} else if (accept("for")) forstmt();
	else if (accept("return")) {
		if (hasret) { c = coerce(expr(1), rettype); out("\tReturn ("); var(c); out(")\n"); }
		else out("\tReturn (None)\n");
	}
	else if (accept("break")) { if (brk == 0) fail("break outside a loop"); jump(brk); }
	else if (accept("continue")) { if (cont == 0) fail("continue outside a loop"); jump(cont); }
	else if (is("{")) block(brk, cont);
	else simple();

	if (!is("}")) expect(";");
}

void block(word brk, word cont) {
	word mark = nsyms;
	expect("{");
	while (!is("}")) {
		if (tk == T_EOF) fail("missing }");
		if (!accept(";")) statement(brk, cont);
	}
	next();
	nsyms = mark;
}

void function(bool ext) {
	struct fun *f;
	word i, t, v, c;
	byte pname[256];

	expect("func");
	if (tk != T_ID || nfuns >= 256 || lenofstr(text) > 31 || findfun(text) != null) fail("bad function name");
	f = &funs[nfuns++];
	copystr(text, f->name);
	next();

	nsyms = 0;
	expect("(");
	while (!is(")")) {
		if (tk != T_ID || f->nparams >= 8) fail("bad parameter");
		copystr(text, pname);
		next();
		t = ptype();
		v = mkvar(t);
		declare(pname, v, t, K_REG);
		f->ptypes[f->nparams++] = (byte)t;
		if (!accept(",")) break;
	}
	expect(")");
	if (is("int") || is("*")) { f->ret = true; f->rtype = (byte)ptype(); }
	hasret = f->ret;
	rettype = (word)f->rtype;

	if (ext) return;

	out("\nFunction ("); out(hasret ? irname(rettype) : "None"); out(") ira_"); out(f->name); out(" (");
	if (f->nparams == 0) out("None");
	for (i = 0; i < f->nparams; i++) { if (i) out(", "); out(irname((word)syms[i].type)); out(" "); var(syms[i].id); }
	out(")\n");

	/* a parameter whose address is taken is copied into a memory cell */
	for (i = 0; i < f->nparams; i++) {
		if (syms[i].type != Y_INT || !addrtaken(syms[i].name)) continue;
		c = newvar(Y_WPTR);
		out("\tAllocate Words 1 Aligned Word -> "); var(c); out("\n");
		out("\tStore "); var(syms[i].id); out(" Into "); var(c); out("\n");
		syms[i].id = c;
		syms[i].kind = K_MEM;
	}

	block(0, 0);
	if (!hasret) out("\tReturn (None)\n");
	else out(isptr(rettype) ? "\tReturn (Null)\n" : "\tReturn (0)\n");
	out("Finish Function ira_"); out(f->name); out("\n");
}

/* imports */

word addmod(byte *name) {
	if (nmods >= MAXMODS) fail("too many imports");
	if (lenofstr(name) > 59) fail("import name too long");
	copystr(name, mods[nmods].name);
	return nmods++;
}

/* append the text of %curr/<name>.ira to src */
void readmod(word m) {
	byte path[256];
	const byte *p;
	byte *name;
	bool ok;
	word fd, n, i, j;

	/* std/ names come from stdpath, everything else from %curr */
	name = mods[m].name;
	p = "%curr/";
	if (name[0] == 's' && name[1] == 't' && name[2] == 'd' && name[3] == '/') {
		p = stdpath;
		name = &name[4];
	}
	j = 0;
	for (i = 0; p[i] != 0; i++) path[j++] = p[i];
	for (i = 0; name[i] != 0; i++) path[j++] = name[i];
	p = ".ira";
	for (i = 0; p[i] != 0; i++) path[j++] = p[i];
	path[j] = (byte)0;

	ok, fd = vfsopen(path, 1);
	if (!ok) fail("cannot open import");
	/* the name as imported, plus .ira, for errors and repeat imports */
	j = lenofstr(mods[m].name);
	for (i = 0; p[i] != 0; i++) mods[m].name[j++] = p[i];
	mods[m].name[j] = (byte)0;
	mods[m].start = used;
	for (;;) {
		if (used >= SRCSIZE) fail("source too large");
		ok, n = vfsread(fd, &src[used], SRCSIZE - used, used - mods[m].start);
		if (!ok) fail("cannot read import");
		if (n == 0) break;
		used += n;
	}
	mods[m].end = used;
	ok, n = vfsclose(fd);
}

/* point the lexer at the start of a module */
void rewindmod(word m) {
	cur = m;
	pos = mods[m].start;
	len = mods[m].end;
	line = 1;
	semi = false;
	next();
}

/* load everything module m imports, then queue m itself */
void loadmod(word m) {
	byte file[64];
	word i, j, p, l, k;
	bool s, found;

	rewindmod(m);
	for (;;) {
		if (accept(";")) continue;
		if (!accept("import")) break;
		if (tk != T_STR) fail("expected a quoted name after import");
		if (lenofstr(text) > 59) fail("import name too long");

		/* loaded modules are named with the .ira suffix */
		j = 0;
		for (i = 0; text[i] != 0; i++) file[j++] = text[i];
		found = false;
		for (k = 2; k < nmods; k++) {
			i = 0;
			while (i < j && mods[k].name[i] == file[i]) i++;
			if (i == j && same(&mods[k].name[i], ".ira")) {
				found = true;
				if (!mods[k].done) fail("import cycle");
			}
		}

		p = pos; l = line; s = semi;	/* just past the name */
		if (!found) {
			k = addmod(text);
			readmod(k);
			loadmod(k);
		}
		cur = m;
		pos = p; line = l; semi = s;
		len = mods[m].end;
		next();
	}
	order[norder++] = m;
	mods[m].done = true;
}

void main(void) {
	byte c[4];
	struct fun *m;
	word i;

	i = addmod("prelude");
	i = addmod("stdin");

	while (prelude[used] != 0) {
		if (used >= SRCSIZE) fail("prelude too large");
		src[used] = prelude[used];
		used++;
	}
	mods[0].end = used;

	mods[1].start = used;
	while (ioread(tstdin, c, 1) == 1) {
		if (used >= SRCSIZE) fail("source too large");
		src[used++] = c[0];
	}
	mods[1].end = used;

	loadmod(0);
	loadmod(1);

	nlabels = 1;			/* 0 means "not in a loop" */
	for (i = 0; i < norder; i++) {
		rewindmod(order[i]);
		while (tk != T_EOF) {
			if (accept(";")) continue;
			if (accept("import")) next();	/* already loaded */
			else function(accept("extern"));
		}
	}
	m = findfun("main");
	if (m == null || m->nparams != 0 || m->ret) fail("need func main()");
}
