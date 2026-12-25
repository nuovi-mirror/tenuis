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
		while (alpha(at(pos)) || digit(at(pos))) put(&n);
	} else if (digit(c)) {
		tk = T_NUM;
		while (digit(at(pos))) put(&n);
		if (at(pos) == '.' && digit(at(pos + 1))) {		/* 1.5 */
			tk = T_FLT; put(&n);
			while (digit(at(pos))) put(&n);
		}
		c = at(pos);
		if ((c == 'e' || c == 'E') && (digit(at(pos + 1)) ||
		    ((at(pos + 1) == '+' || at(pos + 1) == '-') && digit(at(pos + 2))))) {	/* 1e9, 2.5E-3 */
			tk = T_FLT; put(&n);
			if (!digit(at(pos))) put(&n);
			while (digit(at(pos))) put(&n);
		}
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
		    || (d == c && (c == '&' || c == '|' || c == '+' || c == '-'))
		    || (c == '-' && d == '>'))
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
	if (t == Y_DPTR) return "DWord Pointer";
	if (t == Y_FLT) return "Double";
	if (t >= Y_AGG) return "Word Pointer";		/* a struct or union, or a pointer to one */
	return "Word";
}

/* a struct or union value: the IR only sees its address */
bool isagg(word t) { return t >= Y_AGG && t < Y_SPTR; }
bool issptr(word t) { return t >= Y_SPTR && t < Y_SPTR + MAXAGG; }

bool isptr(word t) { return t == Y_WPTR || t == Y_BPTR || t == Y_DPTR || issptr(t); }

/* the type of what a pointer points at (as a value); for a pointer to a struct that is the struct */
word elemtype(word p) {
	if (issptr(p)) return p - Y_SPTR + Y_AGG;
	return p == Y_DPTR ? Y_FLT : Y_INT;
}

/* The IR's Offset moves a Byte Pointer by bytes and a Word Pointer by words,
 * but a DWord Pointer by words too, so an index into floats is doubled first. */
word scaled(word p, word i) {
	word t, w = 2;
	if (issptr(vt[p])) {
		w = aggs[vt[p] - Y_SPTR].size / 4;
		if (w == 1) return i;
	} else if (vt[p] != Y_DPTR) return i;
	t = newvar(Y_INT);
	out("\tMultiply "); var(i); out(", "); num(w); out(" -> "); var(t); out("\n");
	return t;
}

/* eight hex digits of a word */
void hex32(word w) {
	byte h[2];
	word i, d;
	h[1] = (byte)0;
	for (i = 0; i < 8; i++) {
		d = (w >> (28 - i * 4)) & 15;
		if (d < 10) h[0] = (byte)(48 + d); else h[0] = (byte)(55 + d);
		out(h);
	}
}

void fltlit(byte *s) {
	dword mant = 0, lim, bits;
	dword *bp;
	double d, p;
	word i = 0, up = 0, dn = 0, em = 0, k, step, hi, lo;
	bool eneg = false;

	lim = (dword)100000000;
	lim = lim * (dword)1000000000;
	while (digit(s[i])) {
		if (mant < lim) mant = mant * (dword)10 + (dword)((word)s[i] - 48); else up++;
		i++;
	}
	if (s[i] == '.') {
		i++;
		while (digit(s[i])) {
			if (mant < lim) { mant = mant * (dword)10 + (dword)((word)s[i] - 48); dn++; }
			i++;
		}
	}
	if (s[i] == 'e' || s[i] == 'E') {
		i++;
		if (s[i] == '-') { eneg = true; i++; } else if (s[i] == '+') i++;
		while (digit(s[i])) { if (em < 10000) em = em * 10 + ((word)s[i] - 48); i++; }
	}
	if (eneg) dn += em; else up += em;
	/* the value is mant * 10^up / 10^dn */
	if (up >= dn) { up -= dn; dn = 0; } else { dn -= up; up = 0; }

	d = (double)mant;
	if (mant != (dword)0) {
		k = up > dn ? up : dn;
		while (k > 0) {
			step = k > 22 ? 22 : k;
			p = 1.0;
			for (i = 0; i < step; i++) p = p * 10.0;
			if (up > 0) d = d * p; else d = d / p;
			k -= step;
		}
	}
	bp = (dword *)&d;
	bits = *bp;
	hi = (word)(bits >> 32);
	lo = (word)(bits & (dword)4294967295);
	if (((hi >> 20) & 2047) == 2047) fail("float literal out of range");
	out("0x"); hex32(hi); hex32(lo);
}

/* v = 0.0 */
void fzero(word v) { out("\tMove 0x0000000000000000 -> "); var(v); out("\n"); }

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
void jumpzero(word l, word a, byte *cmp) { out("\tGoto .G"); num(l); out(" If "); var(a); out(" "); out(cmp); out(vt[a] == Y_INT ? " 0\n" : vt[a] == Y_FLT ? " 0x0000000000000000\n" : " Null\n"); }
void set(word d, word n) { out("\tMove "); num(n); out(" -> "); var(d); out("\n"); }
void move(word d, word s) { out("\tMove "); var(s); out(" -> "); var(d); out("\n"); }

/* symbols */

/* the symbol called name, or nsyms if there is none */
word findsym(byte *name) {
	word i = nsyms;
	while (i > 0) { i--; if (same(syms[i].name, name)) return i; }
	return nsyms;
}

word lookup(byte *name) {
	word i = findsym(name);
	if (i == nsyms) fail("undeclared variable");
	return i;
}

/* modules */

/* the module that this module calls name: an import, or itself; NOMOD if none */
word findalias(byte *name) {
	word i;
	for (i = 0; i < nimps; i++) if (imps[i].owner == cur && same(imps[i].alias, name)) return imps[i].mod;
	if (same(name, mods[cur].modname)) return cur;
	return NOMOD;
}

void peekname(void) {
	word i = pos, n = 0, m;
	copystr(text, qname);
	qdot = false; qmod = cur;
	if (tk != T_ID || nextch() != '.' || findsym(text) != nsyms) return;
	m = findalias(text);
	if (m == NOMOD) return;
	while (at(i) == ' ' || at(i) == '\t') i++;
	i++;				/* the dot */
	while (at(i) == ' ' || at(i) == '\t') i++;
	if (!alpha(at(i))) return;
	while ((alpha(at(i)) || digit(at(i))) && n < 31) qname[n++] = src[i++];
	qname[n] = (byte)0;
	qdot = true; qmod = m;
}

/* read the name that peekname looked at */
void eatname(void) {
	next();
	if (qdot) { next(); next(); }
}

/* a name from another module must be public */
void needpublic(word m, bool priv) {
	if (m != cur && priv) fail("this name is private to its module");
}

/* structs, unions and enums */

/* the id of the struct or union called name in module m, or NOAGG */
word findaggin(word m, byte *name) {
	word i;
	for (i = 0; i < naggs; i++) {
		if (aggs[i].mod != m || !same(aggs[i].name, name)) continue;
		needpublic(m, aggs[i].priv);
		return i;
	}
	return NOAGG;
}

/* the id of the struct or union called here, which is read; or NOAGG and nothing is */
word aggname(void) {
	word k;
	if (tk != T_ID) return NOAGG;
	peekname();
	k = findaggin(qmod, qname);
	if (k != NOAGG) eatname();
	return k;
}

/* is there an enum type here? if so, read it */
bool enumname(void) {
	word i;
	if (tk != T_ID) return false;
	peekname();
	for (i = 0; i < nenums; i++) {
		if (enames[i].mod != qmod || !same(enames[i].name, qname)) continue;
		needpublic(qmod, enames[i].priv);
		eatname();
		return true;
	}
	return false;
}

/* the index of the enum constant called name in module m, or nconsts */
word findconstin(word m, byte *name) {
	word i;
	for (i = 0; i < nconsts; i++) {
		if (consts[i].mod != m || !same(consts[i].name, name)) continue;
		needpublic(m, consts[i].priv);
		return i;
	}
	return nconsts;
}

/* the index of the field called name of aggregate sid, or nfields */
word findfield(word sid, byte *name) {
	word i;
	for (i = aggs[sid].first; i < aggs[sid].first + aggs[sid].nfields; i++) if (same(fields[i].name, name)) return i;
	return nfields;
}

bool isenumin(word m, byte *name) {
	word i;
	for (i = 0; i < nenums; i++) if (enames[i].mod == m && same(enames[i].name, name)) return true;
	return false;
}

/* does a type name (struct, union or enum) start here? */
bool namedtype(void) {
	word i;
	if (tk != T_ID) return false;
	peekname();
	if (findaggin(qmod, qname) != NOAGG) return true;
	for (i = 0; i < nenums; i++) if (enames[i].mod == qmod && same(enames[i].name, qname)) return true;
	return false;
}

/* a number or an enum constant, and the token after it */
word constnum(void) {
	word n, k;
	if (tk == T_NUM) { n = number(text); next(); return n; }
	if (tk == T_ID) {
		peekname();
		k = findconstin(qmod, qname);
		if (k != nconsts) { n = consts[k].value; eatname(); return n; }
	}
	fail("expected a number or an enum constant");
	return 0;
}

/* the same address as a, but with type t (the IR does not tell them apart) */
word retag(word a, word t) {
	word d = newvar(t);
	move(d, a);
	return d;
}


void declvar(byte *name, word id, word type, word kind) {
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
	word d;
	if (vt[e] == t) return e;
	if (vt[e] == Y_NULL && isptr(t)) return e;
	if (t == Y_BPTR && issptr(vt[e])) {		/* a struct pointer is a *byte as well, as in C's void * */
		d = newvar(Y_BPTR);
		out("\tConvert "); var(e); out(" Into Byte Pointer -> "); var(d); out("\n");
		return d;
	}
	if (isagg(vt[e])) fail("a struct or union is not a value here; use & to point to it");
	if ((vt[e] == Y_INT && t == Y_FLT) || (vt[e] == Y_FLT && t == Y_INT)) fail("type mismatch: use float() or int() to convert");
	fail("type mismatch");
	return 0;
}

/* int(x) and float(x): float to int truncates toward zero */
word convert(word a, word to) {
	word d;
	if (vt[a] == to) return a;
	if (vt[a] == Y_INT && to == Y_FLT) {
		d = newvar(Y_FLT);
		out("\tConvert "); var(a); out(" Into Double Signed -> "); var(d); out("\n");
		return d;
	}
	if (vt[a] == Y_FLT && to == Y_INT) {
		d = newvar(Y_INT);
		out("\tConvert "); var(a); out(" Into Word Signed -> "); var(d); out("\n");
		return d;
	}
	fail("cannot convert this to a number");
	return 0;
}

word number(byte *s) {
	word n = 0, i = 0;
	while (digit(s[i])) { n = n * 10 + ((word)s[i] - 48); i++; }
	return n;
}

/* the function called name that module m declares, or null */
struct fun *findfunin(word m, byte *name) {
	word i;
	for (i = 0; i < nfuns; i++) if (funs[i].mod == m && same(funs[i].name, name)) return &funs[i];
	return null;
}

/* ... and one that this module may call: other modules only show their public functions */
struct fun *funin(word m, byte *name) {
	struct fun *f = findfunin(m, name);
	if (f != null) needpublic(m, f->priv);
	return f;
}

/* a function of the current module */
struct fun *findfun(byte *name) { return findfunin(cur, name); }

/* memory stuff */

/* the address of element i of the pointer or array a */
word index(word a) {
	word i, d;
	if (!isptr(vt[a])) fail("cannot index a number");
	expect("[");
	i = coerce(expr(1), Y_INT);
	expect("]");
	d = newvar(issptr(vt[a]) ? elemtype(vt[a]) : vt[a]);
	i = scaled(a, i);
	out("\tOffset "); var(a); out(" By "); var(i); out(" -> "); var(d); out("\n");
	return d;
}

/* the value of type t at address a; bytes are widened to int. A pointer is
 * loaded from a Word Pointer as t, so t says what the address holds */
word loadt(word a, word t) {
	word b, d;
	if (isagg(t)) fail("a struct or union is not a value here; use one of its fields or & to point to it");
	if (vt[a] == Y_BPTR) {
		b = bytevar();
		out("\tLoad "); var(a); out(" -> "); var(b); out("\n");
		d = newvar(Y_INT);
		out("\tConvert "); var(b); out(" Into Word -> "); var(d); out("\n");
		return d;
	}
	d = newvar(t);
	out("\tLoad "); var(a); out(" -> "); var(d); out("\n");
	return d;
}

/* the value at address a */
word load(word a) { return loadt(a, elemtype(vt[a])); }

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

/* structs and unions */

/* n words of zeroed stack memory: a Word Pointer */
word allocwords(word n) {
	word v = newvar(Y_WPTR);
	out("\tAllocate Words "); num(n); out(" Aligned Word -> "); var(v); out("\n");
	zero(v, n);
	return v;
}

/* *d = *s for two structs or unions of the same type, word by word */
void copyagg(word d, word s) {
	word top = newlabel(), end = newlabel();
	word i = newvar(Y_INT), sp = newvar(Y_WPTR), dp = newvar(Y_WPTR), w = newvar(Y_INT);
	word kd = isagg(vt[d]) ? vt[d] - Y_AGG : vt[d] - Y_SPTR;	/* d may be a pointer, from *p = x */
	if (kd != vt[s] - Y_AGG) fail("type mismatch: not the same struct or union");
	set(i, 0);
	label(top);
	out("\tGoto .G"); num(end); out(" If "); var(i); out(" >= "); num(aggs[kd].size / 4); out("\n");
	out("\tOffset "); var(s); out(" By "); var(i); out(" -> "); var(sp); out("\n");
	out("\tLoad "); var(sp); out(" -> "); var(w); out("\n");
	out("\tOffset "); var(d); out(" By "); var(i); out(" -> "); var(dp); out("\n");
	out("\tStore "); var(w); out(" Into "); var(dp); out("\n");
	out("\tAdd "); var(i); out(", 1 -> "); var(i); out("\n");
	jump(top);
	label(end);
}

word fieldaddr(word a, word fi) {
	word w = fields[fi].offset / 4, t = fields[fi].type, k = fields[fi].kind;
	word d, ap;

	plplace = false;
	if (k == F_VAL || k == F_ARR) {
		/* reach the field through a Word Pointer, then look at it as what it is */
		ap = newvar(Y_WPTR);
		if (w) { out("\tOffset "); var(a); out(" By "); num(w); out(" -> "); var(ap); out("\n"); }
		else move(ap, a);
		if (k == F_VAL) {
			plplace = true; plt = t;
			if (t != Y_FLT) return ap;
			d = newvar(Y_DPTR);
		} else {
			if (t == Y_WPTR) return ap;
			d = newvar(t);
		}
		out("\tConvert "); var(ap); out(" Into "); out(t == Y_BPTR ? "Byte" : "DWord"); out(" Pointer -> "); var(d); out("\n");
		return d;
	}
	d = newvar(t);			/* a struct, or the first of an array of them */
	if (w) { out("\tOffset "); var(a); out(" By "); num(w); out(" -> "); var(d); out("\n"); }
	else move(d, a);
	return d;
}

word postfix(word a, bool place) {
	word sid, fi, t;
	bool arrow;

	plplace = false;
	while (is("[") || is(".") || is("->")) {
		if (plplace) { a = loadt(a, plt); plplace = false; }
		if (is("[")) {
			a = index(a);
			if (isagg(vt[a])) continue;		/* an element that is a struct */
			plplace = true; plt = elemtype(vt[a]);
			continue;
		}
		arrow = is("->");
		next();
		if (tk != T_ID) fail("expected a field name");
		t = vt[a];
		if (issptr(t)) sid = t - Y_SPTR;
		else if (isagg(t) && !arrow) sid = t - Y_AGG;
		else if (arrow && isagg(t)) fail("use . on a struct, -> is for pointers");
		else fail("not a struct, union or pointer to one");
		fi = findfield(sid, text);
		if (fi == nfields) fail("no such field");
		next();
		a = fieldaddr(a, fi);
	}
	if (plplace && !place) { a = loadt(a, plt); plplace = false; }
	return a;
}

/* expressions */

/* call of f, current token is "("; the result goes to *d if wanted */
word call(struct fun *f, bool wanted) {
	word args[8];
	word n = 0, i, d = 0;
	if (f == null) fail("unknown function (define it first, or declare it with a forward declaration)");
	expect("(");
	while (!is(")")) {
		if (n >= 8) fail("too many arguments");
		args[n++] = expr(1);
		if (!accept(",")) break;
	}
	expect(")");
	if (n != f->nparams) fail("wrong number of arguments");
	for (i = 0; i < n; i++) {
		if (isagg(vt[args[i]])) fail("a struct or union cannot be passed by value; pass &x");
		args[i] = coerce(args[i], (word)f->ptypes[i]);
	}
	if (wanted) { if (!f->ret) fail("function has no result"); d = newvar((word)f->rtype); }
	out("\tCall Function ira_"); out(f->cname); out(" (");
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
	word s, a;
	if (tk != T_ID) fail("cannot take the address of this");
	copystr(text, name);
	next();
	s = lookup(name);
	if (is("[") || is(".") || is("->")) {
		a = postfix(rvalue(s), true);
		if (plplace) {
			if (plt != Y_INT && plt != Y_FLT) fail("cannot take the address of a pointer");
			return a;
		}
		if (isagg(vt[a])) return retag(a, vt[a] - Y_AGG + Y_SPTR);
		if (isptr(vt[a])) return a;		/* &a.arr is a.arr */
		fail("cannot take the address of this");
	}
	if (syms[s].kind == K_AGG) return retag(syms[s].id, syms[s].type - Y_AGG + Y_SPTR);
	if (syms[s].kind == K_MEM || syms[s].kind == K_ARR) return syms[s].id;
	fail("cannot take the address of this variable");
	return 0;
}

word atom(void) {
	word d, s, k, n, b, c, w;
	struct fun *f;
	byte name[256];

	if (tk == T_NUM) {
		d = newvar(Y_INT);
		out("\tMove "); out(text); out(" -> "); var(d); out("\n");
		next();
		return d;
	}
	if (tk == T_FLT) {
		d = newvar(Y_FLT);
		out("\tMove "); fltlit(text); out(" -> "); var(d); out("\n");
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
	if (is("float") || is("int")) {		/* float(x), int(x) */
		s = is("float") ? Y_FLT : Y_INT;
		next();
		expect("(");
		d = expr(1);
		expect(")");
		return convert(d, s);
	}
	if (is("sizeof")) {			/* sizeof(int), sizeof(Point) ... in bytes */
		next();
		expect("(");
		k = NOAGG;
		if (accept("int")) n = 4;
		else if (accept("float")) n = 8;
		else if (accept("byte")) n = 1;
		else {
			k = aggname();
			if (k == NOAGG) fail("sizeof needs int, float, byte, or the name of a struct or union");
			if (!aggs[k].done) fail("this struct or union is not complete yet");
			n = aggs[k].size;
		}
		expect(")");
		d = newvar(Y_INT);
		set(d, n);
		return d;
	}
	if (is("new")) {			/* new(Point): a zeroed Point on the heap, or null */
		next();
		expect("(");
		k = aggname();
		if (k == NOAGG) fail("new needs the name of a struct or union");
		if (!aggs[k].done) fail("this struct or union is not complete yet");
		expect(")");
		n = aggs[k].size / 4;
		b = newvar(Y_BPTR); c = newvar(Y_INT); w = newvar(Y_WPTR); d = newlabel();
		set(c, (n + 3) / 4);		/* the allocator counts in units of four words */
		out("\tMove Null -> "); var(w); out("\n");
		out("\tCall Function ira__mem_alloc ("); var(c); out(") -> "); var(b); out("\n");
		jumpzero(d, b, "==");
		out("\tConvert "); var(b); out(" Into Word Pointer Aligned -> "); var(w); out("\n");
		zero(w, n);
		label(d);
		return retag(w, Y_SPTR + k);
	}
	copystr(text, name);
	next();
	if (is("(")) return call(findfun(name), true);
	s = findsym(name);
	if (s == nsyms && is(".") && findalias(name) != NOMOD) {	/* module.name */
		k = findalias(name);
		next();
		if (tk != T_ID) fail("expected a name after .");
		copystr(text, name);
		next();
		if (is("(")) {
			f = funin(k, name);
			if (f == null) fail("this module has no such function");
			return call(f, true);
		}
		k = findconstin(k, name);
		if (k == nconsts) fail("this module has no such function or constant");
		d = newvar(Y_INT);
		set(d, consts[k].value);
		return d;
	}
	if (s == nsyms) {			/* not a variable: an enum constant? */
		k = findconstin(cur, name);
		if (k == nconsts) fail("undeclared variable");
		d = newvar(Y_INT);
		set(d, consts[k].value);
		return d;
	}
	if (syms[s].kind == K_AGG && !aggok && !is(".") && !is("->"))
		fail("a struct or union is not a value here; use one of its fields or & to point to it");
	return rvalue(s);
}

word primary(void) {
	word d, a, l;

	if (accept("-")) {
		a = primary();
		if (vt[a] != Y_FLT) a = coerce(a, Y_INT);
		d = newvar(vt[a]);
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
		if (!isptr(vt[a])) fail("cannot dereference a number");
		if (issptr(vt[a])) return retag(a, elemtype(vt[a]));	/* only good for *p = *q or .field */
		return load(a);
	}
	if (accept("&")) return addrof();
	a = atom();
	return postfix(a, false);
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
	if (vt[a] == Y_FLT && vt[b] == Y_FLT) {
		if (same(op, "%")) fail("% does not apply to a float");
		binop(op, a, b, d);
		return;
	}
	if (vt[a] == Y_FLT || vt[b] == Y_FLT) fail("cannot mix int and float: use float() or int()");
	if (isptr(vt[a]) && vt[b] == Y_INT && (same(op, "+") || same(op, "-"))) {
		b = scaled(a, b);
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
	if (vt[a] == Y_FLT || vt[b] == Y_FLT) {
		if (vt[a] != vt[b]) fail("cannot compare a float with a different type");
	} else if (vt[a] == Y_INT || vt[b] == Y_INT) {
		if (vt[a] != vt[b]) fail("cannot compare an int and a pointer");
	} else if (vt[a] != vt[b] && vt[b] != Y_NULL) fail("cannot compare these pointers");
	set(d, 1); jumpif(l, a, op, b); set(d, 0); label(l);
}

word expr(word minprec) {
	word a = primary(), b, d, p, l, t;
	byte op[4];

	for (p = prec(); p >= minprec; p = prec()) {
		copystr(text, op);
		next();
		if (p == 4 && isptr(vt[a])) t = (word)vt[a];
		else if (p >= 4 && vt[a] == Y_FLT) t = Y_FLT;
		else t = Y_INT;
		d = newvar(t);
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
	if (isagg(t)) fail("a struct or union cannot be copied into a new variable; declare it with var, then assign it");
	if ((t == Y_INT || t == Y_FLT) && addrtaken(name)) {	/* a memory cell, so that &name works */
		v = newvar(t == Y_FLT ? Y_DPTR : Y_WPTR);
		out("\tAllocate Words "); out(t == Y_FLT ? "2" : "1"); out(" Aligned Word -> "); var(v); out("\n");
		out("\tStore ");
		if (init) var(e); else out(t == Y_FLT ? "0x0000000000000000" : "0");
		out(" Into "); var(v); out("\n");
		declvar(name, v, t, K_MEM);
		return;
	}
	v = newvar(t);
	if (init) move(v, e);
	else if (t == Y_INT) set(v, 0);
	else if (t == Y_FLT) fzero(v);
	else { out("\tMove Null -> "); var(v); out("\n"); }
	declvar(name, v, t, K_REG);
}

/* int, float, *int, *byte, *float, or a name: an enum is an int, and a struct
 * or union is itself (Y_AGG + id), or when after a * the pointer (Y_SPTR + id) */
word ptype(void) {
	word k;
	if (accept("*")) {
		if (accept("int")) return Y_WPTR;
		if (accept("byte")) return Y_BPTR;
		if (accept("float")) return Y_DPTR;
		k = aggname();
		if (k != NOAGG) return Y_SPTR + k;
		if (enumname()) return Y_WPTR;
		fail("expected int, byte, float or a struct or union after *");
	}
	if (is("byte")) fail("byte is only used as *byte or [N]byte; use int for a character");
	if (accept("float")) return Y_FLT;
	k = aggname();
	if (k != NOAGG) return Y_AGG + k;
	if (enumname()) return Y_INT;
	expect("int");
	return Y_INT;
}

/* clear the n elements of the array a: Allocate does not */
void zero(word a, word n) {
	word top = newlabel(), end = newlabel();
	word i = newvar(Y_INT), p = newvar((word)vt[a]), j;
	set(i, 0);
	label(top);
	out("\tGoto .G"); num(end); out(" If "); var(i); out(" >= "); num(n); out("\n");
	j = scaled(a, i);
	out("\tOffset "); var(a); out(" By "); var(j); out(" -> "); var(p); out("\n");
	out("\tStore "); out(vt[a] == Y_DPTR ? "0x0000000000000000" : "0"); out(" Into "); var(p); out("\n");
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
		if (!isptr(vt[a])) fail("cannot dereference a number");
		if (issptr(vt[a])) { lvk = L_AGG; lvv = a; lvt = elemtype(vt[a]); return; }	/* *p = q copies a struct */
		lvk = L_MEM; lvv = a; lvt = vt[a]; lve = elemtype(lvt);
		return;
	}
	if (tk != T_ID) fail("expected a statement");
	copystr(text, name);
	next();
	s = lookup(name);
	if (is("[") || is(".") || is("->")) {
		a = postfix(rvalue(s), true);
		if (plplace) { lvk = L_MEM; lvv = a; lvt = vt[a]; lve = plt; }
		else if (isagg(vt[a])) { lvk = L_AGG; lvv = a; lvt = vt[a]; }
		else fail("cannot assign to this");
	} else if (syms[s].kind == K_ARR) fail("cannot assign to an array");
	else if (syms[s].kind == K_AGG) { lvk = L_AGG; lvv = syms[s].id; lvt = syms[s].type; }
	else if (syms[s].kind == K_MEM) { lvk = L_MEM; lvv = syms[s].id; lvt = vt[syms[s].id]; lve = elemtype(lvt); }
	else { lvk = L_REG; lvv = syms[s].id; lvt = syms[s].type; }
}

/* assignment, declaration, x++ or call: the statements allowed in a for header */
void simple(void) {
	byte name[256];
	byte op[4];
	word e, old, r, m;
	struct fun *f;
	byte c;

	if (tk == T_ID) {
		c = nextch();
		if (c == '(') {
			copystr(text, name);
			next();
			call(findfun(name), false);
			return;
		}
		if (c == '.' && findsym(text) == nsyms && findalias(text) != NOMOD) {	/* module.function(...) */
			m = findalias(text);
			next();
			expect(".");
			if (tk != T_ID) fail("expected a function name");
			copystr(text, name);
			next();
			f = funin(m, name);
			if (f == null) fail("this module has no such function");
			call(f, false);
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
	if (lvk == L_AGG) {			/* a = b copies a whole struct or union */
		expect("=");
		aggok = true;
		e = expr(1);
		aggok = false;
		if (!isagg(vt[e])) fail("type mismatch: a struct or union can only be assigned another one");
		copyagg(lvv, e);
		return;
	}
	if (accept("=")) {
		e = expr(1);
		if (lvk == L_REG) move(lvv, coerce(e, lvt));
		else store(lvv, coerce(e, lve));
		return;
	}
	if (is("++") || is("--")) {
		op[0] = text[0]; op[1] = (byte)0;
		next();
		if ((lvk == L_REG ? lvt : lve) == Y_FLT) {
			e = newvar(Y_FLT);
			out("\tMove 0x3FF0000000000000 -> "); var(e); out("\n");	/* 1.0 */
		} else { e = newvar(Y_INT); set(e, 1); }
	} else if (is("+=") || is("-=")) {
		op[0] = text[0]; op[1] = (byte)0;
		next();
		e = expr(1);
	} else fail("expected := = ++ -- += or -=");

	if (lvk == L_REG && lvt == Y_INT) {
		binop(op, lvv, coerce(e, Y_INT), lvv);
		return;
	}
	old = lvk == L_REG ? lvv : loadt(lvv, lve);
	r = newvar(lvk == L_REG ? lvt : lve);
	arith(op, old, e, r);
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
		bool typed = false, done = false;
		copystr(text, name); next();
		if (accept("[")) {		/* var a [N]int  or  [N]byte */
			n = constnum();
			expect("]");
			if (n < 1) fail("bad array size");
			t = aggname();
			if (t != NOAGG) {		/* an array of structs or unions */
				if (!aggs[t].done) fail("this struct or union is not complete yet");
				if (is("=")) fail("arrays cannot have an initializer");
				v = retag(allocwords(n * (aggs[t].size / 4)), Y_SPTR + t);
				declvar(name, v, Y_SPTR + t, K_ARR);
				done = true;
			} else if (enumname()) t = Y_WPTR;
			else if (accept("int")) t = Y_WPTR;
			else if (accept("byte")) t = Y_BPTR;
			else if (accept("float")) t = Y_DPTR;
			else { fail("the elements of an array are int, byte, float, a struct or a union"); t = 0; }
			if (!done) {
				if (is("=")) fail("arrays cannot have an initializer");
				v = newvar(t);
				out("\tAllocate "); out(t == Y_BPTR ? "Bytes " : "Words "); num(t == Y_DPTR ? n * 2 : n);
				out(" Aligned Word -> "); var(v); out("\n");
				zero(v, n);
				declvar(name, v, t, K_ARR);
			}
		} else {
			t = Y_INT;
			if (is("int") || is("byte") || is("float") || is("*") || namedtype()) { t = ptype(); typed = true; }
			if (isagg(t)) {		/* var p Point */
				t -= Y_AGG;
				if (!aggs[t].done) fail("this struct or union is not complete yet");
				if (is("=")) fail("a struct or union cannot have an initializer; assign its fields");
				v = retag(allocwords(aggs[t].size / 4), Y_AGG + t);
				declvar(name, v, Y_AGG + t, K_AGG);
			} else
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

/* work out the IR name of f, which was just added as the last function */
void declfun(struct fun *f, byte *name) {
	word i, n, j;
	if (f->ext || cur == 1) copystr(name, f->cname);	/* C's names, and the program's own */
	else {
		copystr(mods[cur].prefix, f->cname);
		n = lenofstr(f->cname);
		f->cname[n++] = (byte)'.';
		for (j = 0; name[j] != 0; j++) f->cname[n++] = name[j];
		f->cname[n] = (byte)0;
	}
	for (i = 0; i + 1 < nfuns; i++)
		if (same(funs[i].cname, f->cname)) fail("another function in the program has this IR name");
}

void function(bool ext, bool priv) {
	struct fun sig;
	struct fun *f, *prev;
	word i, t, v, c;
	byte pname[256], name[32];
	bool body;

	expect("func");
	if (tk != T_ID || lenofstr(text) > 31) fail("bad function name");
	copystr(text, name);
	next();
	if (is(".")) fail("a function is declared without a module prefix: its module is its file");

	sig.nparams = 0; sig.ret = false; sig.rtype = (byte)0;
	nsyms = 0;
	expect("(");
	while (!is(")")) {
		if (tk != T_ID || sig.nparams >= 8) fail("bad parameter");
		copystr(text, pname);
		next();
		t = ptype();
		if (isagg(t)) fail("a struct or union cannot be passed by value; take a pointer to it");
		v = mkvar(t);
		declvar(pname, v, t, K_REG);
		sig.ptypes[sig.nparams++] = (byte)t;
		if (!accept(",")) break;
	}
	expect(")");
	if (is("int") || is("float") || is("*") || namedtype()) {
		sig.ret = true; sig.rtype = (byte)ptype();
		if (isagg(sig.rtype)) fail("a struct or union cannot be returned by value; return a pointer to it");
	}
	body = is("{");
	if (ext && body) fail("an extern function has no body");

	prev = findfun(name);
	if (prev != null) {			/* it can only be a forward declaration, now defined */
		if (!prev->fwd) fail("this function is already defined");
		if (!body) fail("this function is already declared");
		if (prev->priv != priv) fail("the definition is not as public or private as the declaration");
		if (prev->nparams != sig.nparams || prev->ret != sig.ret || prev->rtype != sig.rtype) fail("this does not match the declaration of the function");
		for (i = 0; i < sig.nparams; i++)
			if (prev->ptypes[i] != sig.ptypes[i]) fail("this does not match the declaration of the function");
		f = prev;
		f->fwd = false;
	} else {
		if (nfuns >= MAXFUNS) fail("too many functions");
		f = &funs[nfuns++];
		copystr(name, f->name);
		f->mod = cur; f->priv = priv; f->ext = ext; f->fwd = !ext && !body;
		f->nparams = sig.nparams; f->ret = sig.ret; f->rtype = sig.rtype;
		for (i = 0; i < sig.nparams; i++) f->ptypes[i] = sig.ptypes[i];
		declfun(f, name);
	}
	hasret = f->ret;
	rettype = (word)f->rtype;

	if (ext || !body) return;

	out("\nFunction ("); out(hasret ? irname(rettype) : "None"); out(") ira_"); out(f->cname); out(" (");
	if (f->nparams == 0) out("None");
	for (i = 0; i < f->nparams; i++) { if (i) out(", "); out(irname((word)syms[i].type)); out(" "); var(syms[i].id); }
	out(")\n");

	/* a parameter whose address is taken is copied into a memory cell */
	for (i = 0; i < f->nparams; i++) {
		if ((syms[i].type != Y_INT && syms[i].type != Y_FLT) || !addrtaken(syms[i].name)) continue;
		c = newvar(syms[i].type == Y_FLT ? Y_DPTR : Y_WPTR);
		out("\tAllocate Words "); out(syms[i].type == Y_FLT ? "2" : "1"); out(" Aligned Word -> "); var(c); out("\n");
		out("\tStore "); var(syms[i].id); out(" Into "); var(c); out("\n");
		syms[i].id = c;
		syms[i].kind = K_MEM;
	}

	block(0, 0);
	if (!hasret) out("\tReturn (None)\n");
	else out(isptr(rettype) ? "\tReturn (Null)\n" : rettype == Y_FLT ? "\tReturn (0x0000000000000000)\n" : "\tReturn (0)\n");
	out("Finish Function ira_"); out(f->cname); out("\n");
}

/* struct, union and enum declarations */

/* field name of aggregate sid; size is its size in bytes, a multiple of 4 */
void addfield(word sid, byte *name, word kind, word type, word count, word size) {
	struct agg *a = &aggs[sid];
	struct field *f;
	if (nfields >= MAXFIELDS) fail("too many fields");
	if (lenofstr(name) > 31) fail("field name too long");
	if (findfield(sid, name) != nfields) fail("this field is already declared");
	f = &fields[nfields++];
	copystr(name, f->name);
	f->type = (byte)type;
	f->kind = (byte)kind;
	f->count = count;
	f->offset = a->isunion ? 0 : a->size;
	if (a->isunion) { if (size > a->size) a->size = size; }
	else a->size += size;
	a->nfields++;
}

void aggdecl(bool isunion, bool priv) {
	struct ename names[8];
	word sid, nn, i, kind, type, count, size, k;

	if (tk != T_ID || lenofstr(text) > 31) fail("expected a name");
	if (findaggin(cur, text) != NOAGG || isenumin(cur, text)) fail("this type is already declared");
	if (naggs >= MAXAGG) fail("too many structs and unions");
	sid = naggs++;
	copystr(text, aggs[sid].name);
	aggs[sid].mod = cur;
	aggs[sid].priv = priv;
	aggs[sid].isunion = isunion;
	aggs[sid].first = nfields;
	aggs[sid].size = 0;
	aggs[sid].nfields = 0;
	aggs[sid].done = false;
	next();
	expect("{");
	while (!is("}")) {
		if (tk == T_EOF) fail("missing }");
		if (accept(";")) continue;
		nn = 0;
		for (;;) {			/* a, b, c */
			if (tk != T_ID) fail("expected a field name");
			if (nn >= 8) fail("too many names in one field declaration");
			if (lenofstr(text) > 31) fail("field name too long");
			copystr(text, names[nn++].name);
			next();
			if (!accept(",")) break;
		}
		count = 0;
		if (accept("[")) {		/* [N]int, [N]byte, [N]float, [N]Name */
			count = constnum();
			if (count < 1) fail("bad array size");
			expect("]");
			k = aggname();
			if (k != NOAGG) {
				if (!aggs[k].done) fail("a struct or union cannot contain itself; use a pointer");
				kind = F_AARR; type = Y_SPTR + k; size = count * aggs[k].size;
			} else {
				kind = F_ARR;
				if (enumname()) type = Y_WPTR;
				else if (accept("int")) type = Y_WPTR;
				else if (accept("byte")) type = Y_BPTR;
				else if (accept("float")) type = Y_DPTR;
				else { fail("the elements of an array are int, byte, float, a struct or a union"); type = 0; }
				if (type == Y_BPTR) size = (count + 3) / 4 * 4;
				else size = count * (type == Y_DPTR ? 8 : 4);
			}
		} else {
			type = ptype();
			if (isagg(type)) {
				k = type - Y_AGG;
				if (!aggs[k].done) fail("a struct or union cannot contain itself; use a pointer");
				kind = F_AGG; size = aggs[k].size;
			} else {
				kind = F_VAL; size = type == Y_FLT ? 8 : 4;
			}
		}
		for (i = 0; i < nn; i++) addfield(sid, names[i].name, kind, type, count, size);
		if (!is("}")) expect(";");
	}
	next();
	if (aggs[sid].nfields == 0) fail("a struct or union needs at least one field");
	aggs[sid].done = true;
}

void enumdecl(bool priv) {
	word v = 0, k;
	bool neg;

	if (tk == T_ID) {
		if (lenofstr(text) > 31) fail("name too long");
		if (findaggin(cur, text) != NOAGG || isenumin(cur, text)) fail("this type is already declared");
		if (nenums >= MAXENUMS) fail("too many enums");
		copystr(text, enames[nenums].name);
		enames[nenums].mod = cur;
		enames[nenums++].priv = priv;
		next();
	}
	expect("{");
	while (!is("}")) {
		if (tk == T_EOF) fail("missing }");
		if (accept(";") || accept(",")) continue;
		if (tk != T_ID || lenofstr(text) > 31) fail("expected a constant name");
		if (findconstin(cur, text) != nconsts) fail("this constant is already declared");
		if (nconsts >= MAXCONSTS) fail("too many enum constants");
		copystr(text, consts[nconsts].name);
		consts[nconsts].mod = cur;
		consts[nconsts].priv = priv;
		next();
		if (accept("=")) {
			neg = accept("-");
			v = constnum();
			if (neg) v = 0 - v;
		}
		consts[nconsts++].value = v;
		v++;
		if (!is("}") && !is(",") && !is(";")) fail("expected , or } after an enum constant");
	}
	next();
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
	defpriv = false;
	next();
}

/* the name a module has unless it says "module name": its file name without
 * the directories and .ira. The program is main. */
void defaultname(word m) {
	byte *n = mods[m].name;
	word i, j = 0, last = 0;
	if (m == 1) { copystr("main", mods[m].modname); return; }
	if (m == 0) { copystr("prelude", mods[m].modname); return; }
	for (i = 0; n[i] != 0; i++) if (n[i] == '/') last = i + 1;
	for (i = last; n[i] != 0 && !same(&n[i], ".ira"); i++) if (j < 31) mods[m].modname[j++] = n[i];
	mods[m].modname[j] = (byte)0;
}

bool isident(byte *n) {
	word i;
	if (!alpha(n[0])) return false;
	for (i = 1; n[i] != 0; i++) if (!alpha(n[i]) && !digit(n[i])) return false;
	return true;
}

/* the start of the IR names of a module's functions: its name, but if another
 * module already has that, with the module number added */
void setprefix(word m) {
	byte b[16];
	word j, n, i;
	copystr(mods[m].modname, mods[m].prefix);
	for (j = 2; j < nmods; j++) {
		if (j == m || !mods[j].done || !same(mods[j].prefix, mods[m].prefix)) continue;
		wordtostr(b, 16, m);
		n = lenofstr(mods[m].prefix);
		if (n > 24) n = 24;
		mods[m].prefix[n++] = (byte)'_';
		for (i = 0; b[i] != 0; i++) mods[m].prefix[n++] = b[i];
		mods[m].prefix[n] = (byte)0;
		return;
	}
}

/* module m calls module k by the name alias */
void addimp(word m, byte *alias, word k) {
	word i;
	for (i = 0; i < nimps; i++) {
		if (imps[i].owner != m || !same(imps[i].alias, alias)) continue;
		if (imps[i].mod == k) return;
		fail("two imports have the same name: give one of them another with import name \"path\"");
	}
	if (nimps >= MAXIMPS) fail("too many imports");
	copystr(alias, imps[nimps].alias);
	imps[nimps].owner = m;
	imps[nimps++].mod = k;
}

/* load everything module m imports, then queue m itself */
void loadmod(word m) {
	byte file[64], alias[32];
	word i, j, p, l, k, fk;
	bool s, found;

	rewindmod(m);
	defaultname(m);
	for (;;) {
		if (accept(";")) continue;
		if (accept("module")) {
			if (tk != T_ID || lenofstr(text) > 31) fail("expected a module name");
			copystr(text, mods[m].modname);
			next();
			continue;
		}
		if (!accept("import")) break;
		alias[0] = (byte)0;
		if (tk == T_ID) {		/* import name "path" */
			if (lenofstr(text) > 31) fail("name too long");
			copystr(text, alias);
			next();
		}
		if (tk != T_STR) fail("expected a quoted name after import");
		if (lenofstr(text) > 59) fail("import name too long");

		/* loaded modules are named with the .ira suffix */
		j = 0;
		for (i = 0; text[i] != 0; i++) file[j++] = text[i];
		found = false; fk = 0;
		for (k = 2; k < nmods; k++) {
			i = 0;
			while (i < j && mods[k].name[i] == file[i]) i++;
			if (i == j && same(&mods[k].name[i], ".ira")) {
				found = true; fk = k;
				if (!mods[k].done) fail("import cycle");
			}
		}

		p = pos; l = line; s = semi;	/* just past the name */
		if (!found) {
			fk = addmod(text);
			readmod(fk);
			loadmod(fk);
		}
		cur = m;
		pos = p; line = l; semi = s;
		len = mods[m].end;
		next();
		if (alias[0] == 0) copystr(mods[fk].modname, alias);
		if (!isident(alias)) fail("this module's name is not a name you can use: write import name \"path\"");
		addimp(m, alias, fk);
	}
	order[norder++] = m;
	mods[m].done = true;
	setprefix(m);
}

void skipimport(void) {
	if (tk == T_ID) next();		/* the name */
	next();				/* the path */
}

/* [private|public] [extern] func ..., struct, union or enum. On a line of its
 * own, private or public sets the default for the declarations after it. */
void decl(void) {
	bool priv = defpriv, ext = false;

	if (is("private") || is("public")) {
		priv = is("private");
		next();
		if (is(";") || tk == T_EOF) { defpriv = priv; return; }
	}
	if (accept("extern")) {
		ext = true;
		if (!is("func")) fail("expected func after extern");
	}
	if (accept("struct")) aggdecl(false, priv);
	else if (accept("union")) aggdecl(true, priv);
	else if (accept("enum")) enumdecl(priv);
	else function(ext, priv);
}

void main(void) {
	byte c[4];
	struct fun *m;
	word i, j;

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
			if (accept("import")) skipimport();	/* already loaded */
			else if (accept("module")) next();
			else decl();
		}
		for (j = 0; j < nfuns; j++) {
			if (funs[j].mod != order[i] || !funs[j].fwd) continue;
			copystr(funs[j].name, text);
			fail("this function is declared but never defined");
		}
	}
	m = findfunin(1, "main");
	if (m == null || m->nparams != 0 || m->ret) fail("need func main()");
}
