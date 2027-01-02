#include <stdint.h>
#include <ctype.h>
#include <float.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "srctoir.h"
#include "helper.h"

void tok_push (Tok **v, int *n, int *cap, Tok t) {
	if (*n >= *cap) {
		*cap = *cap ? *cap * 2 : 256;
		*v = xrealloc(*v, (unsigned long)*cap * sizeof **v);
	}
	(*v)[(*n)++] = t;
}

int starts_float (const char *p) {
	if (*p == '.') return isdigit((unsigned char)p[1]);
	if (!isdigit((unsigned char)*p)) return 0;
	if (p[0] == '0' && (p[1] == 'x' || p[1] == 'X' || p[1] == 'b' || p[1] == 'B')) return 0;
	while (isdigit((unsigned char)*p)) p++;
	return *p == '.' || *p == 'e' || *p == 'E';
}

#define SUF_U 1
#define SUF_LL 2

unsigned long long lex_float (const char **pp) {
	const char *p = *pp, *q = p;
	char buf[400];
	unsigned long long bits;
	double d;
	size_t n;

	while (isdigit((unsigned char)*q)) q++;
	if (*q == '.') {
		q++;
		while (isdigit((unsigned char)*q)) q++;
	}
	if (*q == 'e' || *q == 'E') {
		const char *e = q + 1;

		if (*e == '+' || *e == '-') e++;
		if (!isdigit((unsigned char)*e)) fail("malformed floating-point constant");
		while (isdigit((unsigned char)*e)) e++;
		q = e;
	}
	if (isalnum((unsigned char)*q) || *q == '_')
		fail("a floating-point constant is always a double and takes no suffix");
	if (*q == '.') fail("malformed floating-point constant");
	n = (size_t)(q - p);
	if (n >= sizeof buf) fail("floating-point constant too long");
	memcpy(buf, p, n);
	buf[n] = 0;
	d = strtod(buf, NULL);
	if (d > DBL_MAX) fail("floating-point constant %s is out of range", buf);
	memcpy(&bits, &d, sizeof bits);
	*pp = q;
	return bits;
}

Tok *lex (const char *src, int *count) {
	Tok *v = NULL;
	int n = 0, cap = 0, line = 1;
	const char *p = src;
	Tok t;

	for (;;) {
		cur_line = line;
		if (!*p) break;
		if (*p == '\n') { line++; p++; continue; }
		if (isspace((unsigned char)*p)) { p++; continue; }
		if (p[0] == '/' && p[1] == '/') { while (*p && *p != '\n') p++; continue; }
		if (p[0] == '/' && p[1] == '*') {
			p += 2;
			while (*p && !(p[0] == '*' && p[1] == '/')) { if (*p == '\n') line++; p++; }
			if (!*p) fail("unterminated comment");
			p += 2;
			continue;
		}

		memset(&t, 0, sizeof t);
		t.line = line;


		if (isalpha((unsigned char)*p) || *p == '_') {
			unsigned long i = 0;

			while (isalnum((unsigned char)*p) || *p == '_') {
				if (i >= sizeof t.text - 1) fail("identifier too long");
				t.text[i++] = *p++;
			}
			t.kind = T_IDENT;
		} else if (starts_float(p)) {
			t.kind = T_FLOAT;
			t.num = lex_float(&p);
		} else if (isdigit((unsigned char)*p)) {
			unsigned long long val = 0;
			int base = 10;

			if (p[0] == '0' && (p[1] == 'x' || p[1] == 'X')) { base = 16; p += 2; }
			else if (p[0] == '0' && (p[1] == 'b' || p[1] == 'B')) { base = 2; p += 2; }
			if (hexval(*p) < 0 || hexval(*p) >= base) fail("malformed number");
			while (hexval(*p) >= 0 && hexval(*p) < base) {
				unsigned long long dg = (unsigned long long)hexval(*p++);

				if (val > (~0ULL - dg) / (unsigned)base) fail("integer constant does not fit in 64 bits");
				val = val * (unsigned)base + dg;
			}
			/* suffixes: u, l, ll, and u with either, in either order */
			t.suf = 0;
			if (*p == 'u' || *p == 'U') { t.suf |= SUF_U; p++; }
			if (*p == 'l' || *p == 'L') {
				if (p[1] == *p) { t.suf |= SUF_LL; p += 2; }
				else p++;	/* long is a word */
			}
			if (!(t.suf & SUF_U) && (*p == 'u' || *p == 'U')) { t.suf |= SUF_U; p++; }
			if (isalnum((unsigned char)*p) || *p == '_') fail("malformed number");
			t.kind = T_NUM;
			t.num = val;
		} else if (*p == '\'') {
			int c;

			p++;
			if (*p == '\\') { p++; c = lex_escape(&p); }
			else if (*p && *p != '\'' && *p != '\n') c = (unsigned char)*p++;
			else fail("malformed character constant");
			if (*p != '\'') fail("unterminated character constant");
			p++;
			t.kind = T_NUM;
			t.num = (unsigned)c & 0xFF;
			t.suf = 0;
		} else if (*p == '"') {
			Buf b = {0};

			p++;
			while (*p != '"') {
				if (!*p || *p == '\n') fail("unterminated string");
				if (*p == '\\') { p++; bputc(&b, (char)lex_escape(&p)); }
				else bputc(&b, *p++);
			}
			p++;
			t.kind = T_STR;
			t.str = b.s ? b.s : xstrdup("");
			t.slen = b.len;
		} else {
			int i, done = 0;

			for (i = 0; puncts3[i] && !done; i++)
				if (strncmp(p, puncts3[i], 3) == 0) { memcpy(t.text, p, 3); p += 3; done = 1; }
			for (i = 0; puncts2[i] && !done; i++)
				if (strncmp(p, puncts2[i], 2) == 0) { memcpy(t.text, p, 2); p += 2; done = 1; }
			if (!done) {
				if (!strchr("(){}[];,.:?=<>+-*/%&|^~!", *p)) fail("unexpected character '%c'", *p);
				t.text[0] = *p++;
			}
			t.kind = T_PUNCT;
		}
		tok_push(&v, &n, &cap, t);
	}

	memset(&t, 0, sizeof t);
	t.kind = T_EOF;
	t.line = line;
	tok_push(&v, &n, &cap, t);
	*count = n;
	return v;
}

Tok *cur (void) { 
	return &toks[tp]; 
}

Tok *peekn (int k) {
	int i = tp + k;

	if (i >= ntoks) i = ntoks - 1;
	return &toks[i];
}

void advance (void) {
	if (tp < ntoks - 1) tp++;
	cur_line = toks[tp].line;
}

int tok_is_p (Tok *t, const char *s) { return t->kind == T_PUNCT && strcmp(t->text, s) == 0; }
int tok_is_kw (Tok *t, const char *s) { return t->kind == T_IDENT && strcmp(t->text, s) == 0; }
int is_p (const char *s) { return tok_is_p(cur(), s); }
int is_kw (const char *s) { return tok_is_kw(cur(), s); }

int accept_p (const char *s) {
	if (is_p(s)) { advance(); return 1; }
	return 0;
}

int accept_kw (const char *s) {
	if (is_kw(s)) { advance(); return 1; }
	return 0;
}

void expect_p (const char *s) {
	if (!accept_p(s)) fail("expected '%s'", s);
}

int is_reserved (const char *s) {
	int i;

	for (i = 0; reserved[i]; i++) if (strcmp(s, reserved[i]) == 0) return 1;
	return 0;
}

char *expect_ident (void) {
	char *s;

	if (cur()->kind != T_IDENT || is_reserved(cur()->text)) fail("expected an identifier");
	s = xstrdup(cur()->text);
	advance();
	return s;
}

Sym *typename_at (int i, int *nwords) {
	char buf[80];
	int ends[MAXTYPEWORDS + 1];
	int n = 0, len = 0, k;

	while (n < MAXTYPEWORDS && i + n < ntoks) {
		Tok *t = &toks[i + n];
		int wl;

		if (t->kind != T_IDENT || is_reserved(t->text)) break;
		wl = (int)strlen(t->text);
		if (len + (n ? 1 : 0) + wl >= (int)sizeof buf) break;
		if (n) buf[len++] = ' ';
		memcpy(buf + len, t->text, (unsigned long)wl);
		len += wl;
		ends[++n] = len;
	}
	for (k = n; k >= 1; k--) {
		Sym *s;

		buf[ends[k]] = 0;
		s = lookup(buf);
		if (s && s->kind == S_TYPE) {
			if (nwords) *nwords = k;
			return s;
		}
	}
	return NULL;
}

int tok_is_typename (Tok *t) {
	return typename_at((int)(t - toks), NULL) != NULL;
}

int tok_starts_type (Tok *t) {
	return t->kind == T_IDENT && (strcmp(t->text, "word") == 0 || strcmp(t->text, "dword") == 0 || strcmp(t->text, "double") == 0 || strcmp(t->text, "byte") == 0 ||
		strcmp(t->text, "bool") == 0 || strcmp(t->text, "void") == 0 || strcmp(t->text, "const") == 0 || strcmp(t->text, "volatile") == 0 ||
		strcmp(t->text, "signed") == 0 || strcmp(t->text, "unsigned") == 0 ||
		strcmp(t->text, "struct") == 0 || strcmp(t->text, "union") == 0 || strcmp(t->text, "enum") == 0 ||
		tok_is_typename(t));
}

int match_paren (int i) {
	int depth = 0;

	for (; i < ntoks; i++) {
		if (toks[i].kind != T_PUNCT) continue;
		if (strcmp(toks[i].text, "(") == 0) depth++;
		else if (strcmp(toks[i].text, ")") == 0 && --depth == 0) return i;
	}
	return -1;
}

int match_brace (int i) {
	int depth = 0;

	for (; i < ntoks; i++) {
		if (toks[i].kind != T_PUNCT) continue;
		if (strcmp(toks[i].text, "{") == 0) depth++;
		else if (strcmp(toks[i].text, "}") == 0 && --depth == 0) return i;
	}
	return ntoks;
}

int addr_taken (const char *name, int lo, int hi) {
	int i;

	if (hi > ntoks) hi = ntoks;
	for (i = lo; i + 1 < hi; i++) {
		Tok *t = &toks[i], *n = &toks[i + 1], *p, *a;

		if (!tok_is_p(t, "&") || n->kind != T_IDENT || strcmp(n->text, name) != 0) continue;
		if (i > lo) {
			p = &toks[i - 1];
			if (p->kind == T_NUM || p->kind == T_STR || tok_is_p(p, "]")) continue;
			if (p->kind == T_IDENT && !is_reserved(p->text)) continue;
		}
		/* &a[i], &s.m and &p->m do not take the address of the variable itself */
		a = &toks[i + 2 < ntoks ? i + 2 : ntoks - 1];
		if (tok_is_p(a, "[") || tok_is_p(a, ".") || tok_is_p(a, "->")) continue;
		return 1;
	}
	return 0;
}

Type mkt (Base b) {
	Type t;

	t.base = b; t.ptr = 0; t.bconst = 0; t.tconst = 0; t.rank = 0; t.bvol = 0; t.tvol = 0; t.uns = 0; t.agg = NULL; t.fn = NULL;
	return t;
}

int type_uns (Type t) {
	return t.uns && t.ptr == 0 && (t.base == B_WORD || t.base == B_DWORD);
}

/* an integer type of this base, unsigned as like is */
Type mkt_s (Base b, Type like) {
	Type t = mkt(b);

	t.uns = type_uns(like) && (b == B_WORD || b == B_DWORD);
	return t;
}

int is_intlike (Type t) {
	return t.ptr == 0 && (t.base == B_BYTE || t.base == B_WORD || t.base == B_INT);
}

int is_dwt (Type t) { return t.ptr == 0 && t.base == B_DWORD; }

/* a double */
int is_dbl (Type t) { return t.ptr == 0 && t.base == B_DOUBLE; }

/* a 64-bit scalar: a dword or a double. Both take two words, in memory and in a d register */
int is_wide (Type t) { return is_dwt(t) || is_dbl(t); }

/* any number: a byte, a word, an integer constant or a dword */
int is_arith (Type t) { return is_intlike(t) || is_dwt(t); }

/* any number: an integer type or a double */
int is_num (Type t) { return is_arith(t) || is_dbl(t); }

/* a dword, or an integer constant too big for a word (which can only be one) */
int val_is_d (Val v) { return is_dwt(v.type) || (v.kind == V_LIT && v.wide); }

int is_boolt (Type t) { return t.ptr == 0 && t.base == B_BOOL; }
int is_voidt (Type t) { return t.ptr == 0 && t.base == B_VOID; }
int is_nullt (Type t) { return t.ptr == 0 && t.base == B_NULL; }
int is_ptrt (Type t) { return t.ptr > 0; }
int is_aggt (Type t) { return t.ptr == 0 && t.base == B_AGG; }
int is_voidp (Type t) { return t.ptr == 1 && t.base == B_VOID; }
int same_fnsig (Sym *a, Sym *b);

/* elements in the row a pointer points at */
long long row_len (Type t) {
	long long n = 1;
	int i;

	for (i = 0; i < t.rank; i++) n *= t.dim[i];
	return n;
}

int same_type (Type a, Type b) {
	if (a.rank != b.rank || memcmp(a.dim, b.dim, (unsigned long)a.rank * sizeof *a.dim)) return 0;
	return a.base == b.base && a.ptr == b.ptr && a.agg == b.agg && (a.base != B_FUNC || same_fnsig(a.fn, b.fn));
}

/* two function types are the same when they take and return the same types */
int same_fnsig (Sym *a, Sym *b) {
	int i;

	if (a == b) return 1;
	if (!a || !b) return 0;
	if (a->nrets != b->nrets || a->nparams != b->nparams || a->variadic != b->variadic) return 0;
	for (i = 0; i < a->nrets; i++) if (!same_type(a->rets[i], b->rets[i])) return 0;
	for (i = 0; i < a->nparams; i++) if (!same_type(a->params[i], b->params[i])) return 0;
	return 1;
}

/* a pointer to a function: word (*)(byte *). A pointer to one of those has ptr 2, and so on */
int is_fnptr (Type t) { return t.ptr == 1 && t.base == B_FUNC; }

int same_qtype (Type a, Type b) { return same_type(a, b) && a.bconst == b.bconst && a.tconst == b.tconst; }

int void_param_words (void) {
	int n = 0;

	if (is_kw("void")) {
		n = 1;
	} else {
		Sym *s = typename_at(tp, &n);

		if (!s || !is_voidt(s->type)) return 0;
	}
	return tok_is_p(peekn(n), ")") ? n : 0;
}

char *irtype (Type t) {
	if (t.ptr > 0) {
		if (t.ptr == 1 && (t.base == B_BYTE || t.base == B_BOOL || t.base == B_VOID)) return "Byte Pointer";
		if (t.ptr == 1 && (t.base == B_DWORD || t.base == B_DOUBLE)) return "DWord Pointer";
		return "Word Pointer";
	}
	switch (t.base) {
		case B_VOID: return "None";
		case B_BOOL: return "Boolean";
		case B_BYTE: return "Byte";
		case B_WORD: return t.uns ? "Unsigned Word" : "Word";
		case B_INT: return "Word";
		case B_DWORD: return t.uns ? "Unsigned DWord" : "DWord";
		case B_DOUBLE: return "Double";
		case B_NULL: return "Word Pointer";
		case B_AGG: return "Word Pointer";	/* the IR only ever sees the address of a struct */
		case B_FUNC: return "Word Pointer";
	}
	return "?";
}

const char *agg_name (Agg *a) {
	char buf[128];

	snprintf(buf, sizeof buf, "%s %s", a->isunion ? "union" : "struct", a->tag[0] ? a->tag : "<anonymous>");
	return buf;
}

const char *tstr (Type t) {
	char buf[16][128];
	int k;
	char *b = buf[k++ & 15];
	const char *bn = "?";
	int i, n = 0;

	if (t.base == B_FUNC && t.fn && t.ptr > 0) {	/* word (*)(byte *, word) */
		Sym *f = t.fn;
		char r[128], ps[128], st[16];
		int j;

		snprintf(r, sizeof r, "%s", f->nrets ? tstr(f->rets[0]) : "void");
		ps[0] = 0;
		for (j = 0; j < f->nparams; j++) {
			size_t l = strlen(ps);

			snprintf(ps + l, sizeof ps - l, "%s%s", j ? ", " : "", tstr(f->params[j]));
		}
		if (f->variadic) {
			size_t l = strlen(ps);

			snprintf(ps + l, sizeof ps - l, "%s...", f->nparams ? ", " : "");
		}
		if (!f->nparams && !f->variadic) snprintf(ps, sizeof ps, "void");
		for (j = 0; j < t.ptr && j < 8; j++) st[j] = '*';
		st[j] = 0;
		snprintf(b, 128, "%s (%s)(%s)", r, st, ps);
		return b;
	}
	switch (t.base) {
		case B_VOID: bn = "void"; break;
		case B_BOOL: bn = "bool"; break;
		case B_BYTE: bn = "byte"; break;
		case B_WORD: bn = "word"; break;
		case B_DWORD: bn = "dword"; break;
		case B_DOUBLE: bn = "double"; break;
		case B_INT: bn = "integer"; break;
		case B_NULL: bn = "null"; break;
		case B_AGG: bn = t.agg ? agg_name(t.agg) : "struct"; break;
		case B_FUNC: bn = "function"; break;
	}
	n += snprintf(b + n, 128 - (unsigned long)n, "%s%s%s", t.bconst ? "const " : "", t.uns && (t.base == B_BYTE || t.base == B_WORD || t.base == B_DWORD) ? "unsigned " : "", bn);
	if (t.ptr) n += snprintf(b + n, 128 - (unsigned long)n, " ");
	for (i = 0; i < t.ptr && n < 124; i++) b[n++] = '*';
	b[n] = 0;
	for (i = 0; i < t.rank && n < 112; i++) n += snprintf(b + n, 128 - (unsigned long)n, "[%d]", t.dim[i]);
	return b;
}

Type pointee (Type p) {
	Type e = p;

	e.ptr--;
	e.tconst = (e.ptr == 0) ? e.bconst : 0;
	e.tvol = (e.ptr == 0) ? e.bvol : 0;
	return e;
}

Type pointer_to (Type e) {
	Type p = e;

	p.ptr++;
	p.bconst = (e.ptr == 0) ? e.tconst : e.bconst;
	p.bvol = (e.ptr == 0) ? e.tvol : e.bvol;
	p.tconst = 0;
	p.tvol = 0;
	return p;
}

int type_bytes (Type t) {
	if (is_aggt(t)) {
		if (!t.agg->complete) fail("%s is incomplete (its members have not been declared yet)", agg_name(t.agg));
		return t.agg->size;
	}
	if (t.ptr == 0 && (t.base == B_BYTE || t.base == B_BOOL)) return 1;
	if (t.ptr == 0 && (t.base == B_DWORD || t.base == B_DOUBLE)) return 8;
	return 4;
}

int elem_units (Type p) {
	if (p.ptr == 1 && (p.base == B_AGG || p.base == B_DWORD || p.base == B_DOUBLE)) return type_bytes(pointee(p)) / 4;
	return 1;
}

void scope_push (void) {
	if (nscopes >= 128) fail("blocks nested too deeply");
	scopes[nscopes++] = nsyms;
}

void scope_pop (void) { nsyms = scopes[--nscopes]; }

Sym *lookup (const char *name) {
	int i;

	for (i = nsyms - 1; i >= 0; i--) if (strcmp(syms[i]->name, name) == 0) return syms[i];
	return NULL;
}

Sym *lookup_here (const char *name) {
	int i, lo = nscopes ? scopes[nscopes - 1] : 0;

	for (i = nsyms - 1; i >= lo; i--) if (strcmp(syms[i]->name, name) == 0) return syms[i];
	return NULL;
}

Sym *sym_add (const char *name, int kind) {
	Sym *s = xmalloc(sizeof *s);

	memset(s, 0, sizeof *s);
	snprintf(s->name, sizeof s->name, "%s", name);
	s->kind = kind;
	if (nsyms >= symcap) {
		symcap = symcap ? symcap * 2 : 64;
		syms = xrealloc(syms, (unsigned long)symcap * sizeof *syms);
	}
	syms[nsyms++] = s;
	return s;
}

int name_used (const char *n) {
	int i;

	for (i = 0; i < nused; i++) if (strcmp(used[i], n) == 0) return 1;
	return 0;
}

void use_name (char *n) {
	if (nused >= usedcap) {
		usedcap = usedcap ? usedcap * 2 : 64;
		used = xrealloc(used, (unsigned long)usedcap * sizeof *used);
	}
	used[nused++] = n;
}

void use_global_name (char *n) {
	int i;

	use_name(n);
	for (i = nused - 1; i > nglobal_used; i--) used[i] = used[i - 1];
	used[nglobal_used++] = n;
}

char *unique_ir (const char *base) {
	char *n = xstrdup(base);
	int k = 1;

	while (name_used(n)) n = xsprintf("%s.%d", base, k++);
	use_name(n);
	return n;
}

#define VOL(t) ((t).tvol ? "Volatile " : "")

void emit (const char *fmt, ...) {
	va_list ap;

	if (!F) fail("internal error: no function to emit into");
	bputc(&F->body, '\t');
	va_start(ap, fmt);
	bvprintf(&F->body, fmt, ap);
	va_end(ap);
	bputc(&F->body, '\n');
}

char *new_temp (Type t) {
	char *n = xsprintf(".t%d", F->ntemp++);

	bprintf(&F->defs, "\tDefine %s %s\n", irtype(t), n);
	return n;
}

char *new_label (void) { return xsprintf(".L%d", F->nlabel++); }
void place_label (const char *l) { bprintf(&F->body, "%s:\n", l); }

Val reg_val (Type t, const char *op) {
	Val v;

	memset(&v, 0, sizeof v);
	v.kind = V_REG;
	v.type = t;
	snprintf(v.op, sizeof v.op, "%s", op);
	return v;
}

Val lit_int (long long n) {
	Val v;

	memset(&v, 0, sizeof v);
	v.kind = V_LIT;
	v.type = mkt(B_INT);
	v.lit = n;
	v.wide = n < -2147483648LL || n > 4294967295LL;
	snprintf(v.op, sizeof v.op, "%lld", n);
	return v;
}

/* a double constant, from the bits of the number */
Val lit_dbl (unsigned long long bits) {
	Val v;

	memset(&v, 0, sizeof v);
	v.kind = V_LIT;
	v.type = mkt(B_DOUBLE);
	v.lit = (long long)bits;
	snprintf(v.op, sizeof v.op, "0x%016llX", bits);
	return v;
}

/* the double 0.0 as an operand, for testing a double against zero */
#define DZERO "0x0000000000000000"

const char *inv_cmp (const char *op) {
	if (strcmp(op, "==") == 0) return "!=";
	if (strcmp(op, "!=") == 0) return "==";
	if (strcmp(op, "<") == 0) return ">=";
	if (strcmp(op, ">=") == 0) return "<";
	if (strcmp(op, ">") == 0) return "<=";
	return ">";
}

const char *inv_cmp_f (const char *op) {
	if (strcmp(op, "==") == 0) return "!=";
	if (strcmp(op, "!=") == 0) return "==";
	if (strcmp(op, "<") == 0) return "!<";
	if (strcmp(op, "!<") == 0) return "<";
	if (strcmp(op, "<=") == 0) return "!<=";
	if (strcmp(op, "!<=") == 0) return "<=";
	if (strcmp(op, ">") == 0) return "!>";
	if (strcmp(op, "!>") == 0) return ">";
	if (strcmp(op, ">=") == 0) return "!>=";
	return ">=";
}

/* the opposite of a lazy comparison */
const char *inv_of (Val v) {
	return v.fcmp ? inv_cmp_f(v.cmp) : inv_cmp(v.cmp);
}

/* load memory and decay arrays; comparisons stay lazy */
Val rv (Val v) {
	if (v.kind == V_MEM) {
		char *t;

		if (is_aggt(v.type))
			fail("a %s cannot be used as a value here (use one of its members, take its address with '&', or assign it to another one)", agg_name(v.type.agg));
		t = new_temp(v.type);

		emit("%sLoad %s -> %s", VOL(v.type), v.op, t);
		return reg_val(v.type, t);
	}
	if (v.kind == V_ARR) {
		v.kind = V_REG;
		v.aligned = 1;
		v.isvar = 0;
	}
	if (v.discard) fail("'_' can only be assigned to");
	return v;
}

/* a real value: also turns a lazy comparison into a Boolean */
Val mat (Val v) {
	v = rv(v);
	if (v.kind == V_CMP) {
		char *t = new_temp(mkt(B_BOOL));

		emit("Compare %s %s %s -> %s", v.a, v.cmp, v.b, t);
		return reg_val(mkt(B_BOOL), t);
	}
	if (is_voidt(v.type)) fail("expression has no value");
	return v;
}

Val emit_convert (Val v, Type to, int aligned) {
	char *t = new_temp(to);

	emit("Convert %s Into %s%s -> %s", v.op, irtype(to), aligned ? " Aligned" : "", t);
	return reg_val(to, t);
}

Val to_word (Val v) {
	if (v.type.ptr == 0 && v.type.base == B_BYTE) return emit_convert(v, mkt(B_WORD), 0);
	if (is_dwt(v.type)) {			/* the low word */
		if (v.kind == V_LIT) {
			Val r = lit_int((long long)((unsigned long long)v.lit & 0xFFFFFFFFULL));

			r.type = mkt(B_WORD);
			return r;
		}
		return emit_convert(v, mkt(B_WORD), 0);
	}
	if (v.kind == V_LIT && v.wide) fail("constant %s does not fit in a word", v.op);
	return v;
}

/* a byte, word or integer as a dword. a constant keeps its exact value, and a
   variable is zero extended (see __sext for the other way) */
Val to_dword (Val v) {
	if (is_dwt(v.type)) return v;
	if (v.kind == V_LIT) {
		v.type = mkt(B_DWORD);
		return v;
	}
	if (v.type.ptr == 0 && v.type.base == B_WORD && !type_uns(v.type)) {
		char *n = new_temp(mkt(B_DWORD));

		emit("Convert %s Into DWord Signed -> %s", v.op, n);
		v = reg_val(mkt(B_DWORD), n);
		return v;
	}
	return emit_convert(v, mkt(B_DWORD), 0);
}

Val resign (Val v, Type to);

Val to_dword_as (Val v, Type to) {
	Type t = mkt_s(B_DWORD, to);

	if (v.kind == V_LIT) {
		v.type = t;
		return v;
	}
	if (v.type.ptr == 0 && v.type.base == B_WORD && !type_uns(v.type)) {
		char *n = new_temp(mkt(B_DWORD));

		emit("Convert %s Into DWord Signed -> %s", v.op, n);
		v = reg_val(mkt(B_DWORD), n);
		return resign(v, to);
	}
	return emit_convert(v, t, 0);
}

Val resign (Val v, Type to) {
	Type t = mkt_s(to.base, to);
	char *n;

	if (type_uns(v.type) == type_uns(t)) return v;
	if (v.kind == V_LIT) {
		v.type = t;
		return v;
	}
	n = new_temp(t);
	emit("Move %s -> %s", v.op, n);
	return reg_val(t, n);
}

Val uns_lit (Val v, Val other) {
	char *t;

	if (v.kind != V_LIT || !type_uns(v.type) || (other.kind != V_LIT && type_uns(other.type))) return v;
	t = new_temp(v.type);
	emit("Move %s -> %s", v.op, t);
	return reg_val(v.type, t);
}

Val to_double (Val v, int sgn) {
	char *t;

	if (!type_uns(v.type) && (v.type.base == B_WORD || v.type.base == B_DWORD)) sgn = 1;

	if (is_dbl(v.type)) return v;
	if (v.kind == V_LIT && is_arith(v.type)) {
		/* the value as written: lit, or 2^64 more if it was an integer constant of 2^63 or over */
		double d = v.big ? (double)(unsigned long long)v.lit : (double)v.lit;
		unsigned long long bits;

		memcpy(&bits, &d, sizeof bits);
		return lit_dbl(bits);
	}
	t = new_temp(mkt(B_DOUBLE));
	emit("Convert %s Into Double%s -> %s", v.op, sgn ? " Signed" : "", t);
	return reg_val(mkt(B_DOUBLE), t);
}

Val from_double (Val v, Type to, int sgn) {
	char *t = new_temp(to);

	emit("Convert %s Into %s%s -> %s", v.op, irtype(to), sgn ? " Signed" : "", t);
	return reg_val(to, t);
}

int lenient_convert = 0;
int extra_lenient_convert = 0;

int is_zero_lit (Val v) {
	return v.kind == V_LIT && v.lit == 0 && is_intlike(v.type);
}

int lenient_castable (Type from, Type to) {
	int scalar = is_arith(from) || is_boolt(from) || is_ptrt(from) || is_nullt(from);

	if (!scalar || is_voidt(to) || is_aggt(to) || is_nullt(to)) return 0;
	if (to.ptr > 0) return 1;
	return to.base == B_BOOL || to.base == B_BYTE || to.base == B_WORD || to.base == B_DWORD;
}

Val implicit (Val v, Type to, const char *what) {
	Type from;

	v = mat(v);
	from = v.type;
	if (to.ptr == 0 && to.base == B_DOUBLE) {
		if (is_dbl(from)) return v;
		/* a byte, a word or an integer constant fits in a double as it is. A dword or a bool
		   needs a cast, unless the conversions are lenient (a dword with over 53 bits is rounded) */
		if (is_intlike(from)) return to_double(v, 0);
		if (lenient_convert && (is_dwt(from) || is_boolt(from))) return to_double(v, 0);
		fail("%s: cannot convert %s to double%s", what, tstr(from), (is_dwt(from) || is_boolt(from)) ? " (use a cast)" : "");
	}
	if (is_dbl(from)) {
		if (to.ptr == 0 && (to.base == B_BOOL || to.base == B_BYTE || to.base == B_WORD || to.base == B_DWORD)) {
			/* ISO C converts a double to an integer or a bool on its own; Tenuis C wants a cast */
			if (lenient_convert) return do_cast(v, to);
			fail("%s: cannot convert double to %s (use a cast%s)", what, tstr(to),
			     to.base == B_BOOL ? " or compare it with 0.0" : "");
		}
		fail("%s: cannot convert double to %s", what, tstr(to));
	}
	if (to.ptr == 0) {
		if (to.base == B_BOOL) {
			if (is_boolt(from)) return v;
			/* ISO: any scalar converts to a bool, true unless it is zero or null */
			if (lenient_convert && (is_ptrt(from) || is_nullt(from))) return do_cast(v, to);
			if (lenient_convert && is_arith(from)) {
				char *t;

				if (v.kind == V_LIT) return reg_val(mkt(B_BOOL), v.lit ? "True" : "False");
				t = new_temp(mkt(B_BOOL));
				emit("Compare %s != 0 -> %s", v.op, t);
				return reg_val(mkt(B_BOOL), t);
			}
		} else if (to.base == B_DWORD) {
			if (is_dwt(from)) return v;
			if (lenient_convert && is_boolt(from)) return emit_convert(v, mkt(B_DWORD), 0);
			if (is_intlike(from)) return to_dword(v);
		} else if (to.base == B_BYTE || to.base == B_WORD) {
			if (lenient_convert && is_boolt(from)) return emit_convert(v, mkt(to.base), 0);
			if (is_arith(from)) {
				if (v.kind == V_LIT) {
					if (to.base == B_BYTE && (v.lit < 0 || v.lit > 255)) {
						if (!lenient_convert)
							fail("%s: constant %lld does not fit in a byte", what, v.lit);
						v.lit &= 0xFF;
						snprintf(v.op, sizeof v.op, "%lld", v.lit);
					} else if (to.base == B_WORD && v.wide) {
						if (!lenient_convert)
							fail("%s: constant %s does not fit in a word (use a dword)", what, v.op);
						v.lit = (long long)((unsigned long long)v.lit & 0xFFFFFFFFULL);
						v.wide = 0;
						snprintf(v.op, sizeof v.op, "%lld", v.lit);
					}
					v.type = mkt(to.base);
					return v;
				}
				if (from.base == to.base) return v;
				return emit_convert(v, mkt(to.base), 0);
			}
		}
	} else {
		if (is_nullt(from)) { v.type = to; return v; }
		/* ISO: a constant 0 is a null pointer */
		if (lenient_convert && is_zero_lit(v)) { v = reg_val(to, "Null"); return v; }
		if (is_ptrt(from) && same_type(from, to)) {
			if (from.bconst && !to.bconst) fail("%s: discards const (%s to %s)", what, tstr(from), tstr(to));
			return v;
		}
		/* void * converts implicitly to and from any other pointer type */
		if (is_ptrt(from) && (is_voidp(from) || is_voidp(to)) && !is_fnptr(from) && !is_fnptr(to)) {
			if (from.bconst && !to.bconst) fail("%s: discards const (%s to %s)", what, tstr(from), tstr(to));
			return do_cast(v, to);
		}
	}
	if (extra_lenient_convert && lenient_castable(from, to)) {
		Type wt = mkt(B_WORD);

		if (is_ptrt(from) && is_ptrt(to) && from.bconst && !to.bconst)
			fail("%s: discards const (%s to %s)", what, tstr(from), tstr(to));
		/* pointers and bools reach a byte or a pointer by way of a word */
		if ((to.ptr == 0 && to.base == B_BYTE && (is_ptrt(from) || is_nullt(from))) ||
		    (to.ptr > 0 && is_boolt(from)))
			return do_cast(do_cast(v, wt), to);
		return do_cast(v, to);
	}
	fail("%s: cannot convert %s to %s", what, tstr(from), tstr(to));
}

Val do_cast (Val v, Type to) {
	Type from;

	v = mat(v);
	from = v.type;
	if (is_voidt(to)) fail("cannot cast to void");
	if (to.ptr == 0 && to.base == B_DOUBLE) {
		if (is_dbl(from)) return v;
		if (is_arith(from) || is_boolt(from)) return to_double(v, 0);
		fail("cannot cast %s to double", tstr(from));
	}
	if (is_dbl(from)) {
		if (to.ptr > 0 || is_aggt(to)) fail("cannot cast a double to %s", tstr(to));
		if (to.base == B_BOOL) {				/* true unless it is zero (a NaN is not zero) */
			char *t = new_temp(mkt(B_BOOL));

			emit("Compare %s != %s -> %s", v.op, DZERO, t);
			return reg_val(mkt(B_BOOL), t);
		}
		if (to.base == B_BYTE || to.base == B_WORD || to.base == B_DWORD) return from_double(v, to, (to.base == B_WORD || to.base == B_DWORD) && !to.uns);
		fail("cannot cast a double to %s", tstr(to));
	}
	if (to.ptr == 0) {
		if (to.base == B_BOOL) {
			char *t = new_temp(mkt(B_BOOL));

			if (is_boolt(from)) return v;
			if (is_ptrt(from) || is_nullt(from)) emit("Compare %s != Null -> %s", v.op, t);
			else emit("Compare %s != 0 -> %s", v.op, t);
			return reg_val(mkt(B_BOOL), t);
		}
		if (to.base == B_DWORD) {
			if (is_dwt(from)) return resign(v, to);
			if (is_intlike(from)) return to_dword_as(v, to);
			if (is_boolt(from) || is_ptrt(from) || is_nullt(from)) return emit_convert(v, mkt_s(B_DWORD, to), 0);
		}
		if (is_dwt(from)) {			/* to a byte or a word: the low part */
			if (v.kind == V_LIT) {
				long long n = to.base == B_BYTE ? (v.lit & 0xFF) : (long long)((unsigned long long)v.lit & 0xFFFFFFFFULL);
				Val r = lit_int(n);

				r.type = mkt_s(to.base, to);
				return r;
			}
			return emit_convert(v, mkt_s(to.base, to), 0);
		}
		if (is_intlike(from)) {
			if (v.kind == V_LIT) {
				long long n = to.base == B_BYTE ? (v.lit & 0xFF) :
					v.wide ? (long long)((unsigned long long)v.lit & 0xFFFFFFFFULL) : v.lit;
				Val r = lit_int(n);

				r.type = mkt_s(to.base, to);
				return r;
			}
			if (from.base == to.base) return resign(v, to);
			return emit_convert(v, mkt_s(to.base, to), 0);
		}
		if (is_boolt(from)) return emit_convert(v, mkt_s(to.base, to), 0);
		if ((is_ptrt(from) || is_nullt(from)) && to.base == B_WORD) return emit_convert(v, mkt_s(B_WORD, to), 0);
	} else {
		if (is_nullt(from)) { v.type = to; return v; }
		if (is_dwt(from)) return do_cast(do_cast(v, mkt(B_WORD)), to);	/* by way of its low word */
		if (is_ptrt(from)) {
			if (strcmp(irtype(from), irtype(to)) == 0) { v.type = to; return v; }
			v.aligned = v.aligned && strcmp(irtype(from), "Byte Pointer") == 0;
			v = emit_convert(v, to, v.aligned);
			return v;
		}
		if (from.ptr == 0 && (from.base == B_WORD || from.base == B_INT)) return emit_convert(v, to, 0);
	}
	fail("cannot cast %s to %s", tstr(from), tstr(to));
}

/* operations and such */
Val ptr_offset (Val p, Val i, int neg, const char *dest) {
	char *d;
	char opnd[96];
	int units = (int)(elem_units(p.type) * row_len(p.type));

	i = to_word(i);
	if (i.kind == V_LIT) {
		snprintf(opnd, sizeof opnd, "%lld", (neg ? -i.lit : i.lit) * units);
	} else {
		char *src = i.op;

		if (units != 1) {
			char *m = new_temp(mkt(B_WORD));

			emit("Multiply %s, %d -> %s", src, units, m);
			src = m;
		}
		if (neg) {
			char *t = new_temp(mkt(B_WORD));

			emit("Negate %s -> %s", src, t);
			src = t;
		}
		snprintf(opnd, sizeof opnd, "%s", src);
	}
	d = dest ? (char *)dest : new_temp(p.type);
	emit("Offset %s By %s -> %s", p.op, opnd, d);
	return reg_val(p.type, d);
}

int fold (const char *op, Val l, Val r, Type rt, Val *out) {
	int wide = rt.base == B_DWORD, bits = wide ? 64 : 32, uns = rt.uns;
	unsigned long long mask = wide ? ~0ULL : 0xFFFFFFFFULL;
	unsigned long long a = (unsigned long long)l.lit & mask, b = (unsigned long long)r.lit & mask, x;
	long long sa = wide ? (long long)a : (int32_t)a, sb = wide ? (long long)b : (int32_t)b;

	if (!strcmp(op, "+")) x = a + b;
	else if (!strcmp(op, "-")) x = a - b;
	else if (!strcmp(op, "*")) x = a * b;
	else if (!strcmp(op, "&")) x = a & b;
	else if (!strcmp(op, "|")) x = a | b;
	else if (!strcmp(op, "^")) x = a ^ b;
	else if (!strcmp(op, "<<") || !strcmp(op, ">>")) {
		if (b >= (unsigned)bits) return 0;
		if (op[0] == '<') x = a << b;
		else x = !uns && sa < 0 ? ~(~(unsigned long long)sa >> b) : a >> b;
	} else if (!strcmp(op, "/") || !strcmp(op, "%")) {
		if (b == 0 || (!uns && sb == -1 && sa == (wide ? INT64_MIN : INT32_MIN))) return 0;
		if (uns) x = op[0] == '/' ? a / b : a % b;
		else x = (unsigned long long)(op[0] == '/' ? sa / sb : sa % sb);
	} else return 0;

	x &= mask;
	*out = lit_int((long long)x);	/* a word zero extends, as one in a register does */
	out->type = rt;
	if (wide) out->big = uns && x > 0x7FFFFFFFFFFFFFFFULL;
	return 1;
}

Val do_arith (const char *op, Val l, Val r, const char *dest) {
	const char *kind = op;
	char *d;
	Type wt = mkt(B_WORD), rt;
	int shift = !strcmp(op, "<<") || !strcmp(op, ">>");
	int untyped = l.type.base == B_INT && r.type.base == B_INT;
	int bitpat = shift && l.kind == V_LIT && l.type.base == B_INT && (l.big || l.lit > 0);	/* 0xFFFFFFFF */

	if (is_fnptr(l.type) || is_fnptr(r.type))
		fail("invalid arithmetic on a function pointer: %s %s %s", tstr(l.type), op, tstr(r.type));
	if (is_voidp(l.type) || is_voidp(r.type))
		fail("invalid arithmetic on a void pointer: %s %s %s", tstr(l.type), op, tstr(r.type));
	if (strcmp(op, "+") == 0 && is_ptrt(l.type) && is_arith(r.type)) return ptr_offset(l, r, 0, dest);
	if (strcmp(op, "+") == 0 && is_arith(l.type) && is_ptrt(r.type)) return ptr_offset(r, l, 0, dest);
	if (strcmp(op, "-") == 0 && is_ptrt(l.type) && is_arith(r.type)) return ptr_offset(l, r, 1, dest);
	if (is_ptrt(l.type) || is_ptrt(r.type) || is_nullt(l.type) || is_nullt(r.type))
		fail("invalid pointer arithmetic: %s %s %s", tstr(l.type), op, tstr(r.type));
	if ((is_dbl(l.type) || is_dbl(r.type)) && is_num(l.type) && is_num(r.type) &&
	    (strcmp(op, "+") == 0 || strcmp(op, "-") == 0 || strcmp(op, "*") == 0 || strcmp(op, "/") == 0)) {
		Type dt = mkt(B_DOUBLE);

		l = implicit(l, dt, "arithmetic");
		r = implicit(r, dt, "arithmetic");
		d = dest ? (char *)dest : new_temp(dt);
		if (strcmp(op, "+") == 0) emit("Add %s, %s -> %s", l.op, r.op, d);
		else if (strcmp(op, "-") == 0) emit("Subtract %s From %s -> %s", r.op, l.op, d);
		else if (strcmp(op, "*") == 0) emit("Multiply %s, %s -> %s", l.op, r.op, d);
		else emit("Divide %s By %s -> %s", l.op, r.op, d);
		return reg_val(dt, d);
	}
	if (!is_arith(l.type) || !is_arith(r.type))
		fail("operator '%s' needs integer operands, not %s and %s", op, tstr(l.type), tstr(r.type));
	if (shift && val_is_d(l)) {		/* the result is as wide as the left side; the count may be a word */
		l = to_dword(l);
		if (!is_dwt(r.type)) r = to_word(r);
		rt = mkt_s(B_DWORD, l.type);		/* as the left side is */
	} else if (shift) {			/* a word, shifted by a count that is at most 63 anyway */
		l = to_word(l);
		r = to_word(r);
		rt = mkt_s(B_WORD, l.type);
	} else if (val_is_d(l) || val_is_d(r)) {	/* a dword beside anything: both are dwords */
		l = to_dword(l);
		r = to_dword(r);
		rt = mkt(B_DWORD);
		rt.uns = type_uns(l.type) || type_uns(r.type);	/* a word beside it is a dword, not unsigned */
	} else {
		l = to_word(l);
		r = to_word(r);
		rt = wt;
		rt.uns = type_uns(l.type) || type_uns(r.type);
	}
	if (bitpat) rt.uns = 1;
	if (!dest && l.kind == V_LIT && r.kind == V_LIT) {
		Val v;

		/* two plain constants stay a plain constant, which converts as freely as they did */
		if (untyped && rt.base == B_WORD) rt = mkt(B_INT);
		if (bitpat) rt.uns = 1;	/* fold zero-fills; an int constant is never type_uns */
		if (fold(kind, l, r, rt, &v)) return v;
		if (rt.base == B_INT) rt = wt;
	}
	if (!strcmp(kind, "/") || !strcmp(kind, "%")) {
		l = uns_lit(l, r);
		r = uns_lit(r, l);
	}
	d = dest ? (char *)dest : new_temp(rt);
	if (strcmp(kind, "+") == 0) emit("Add %s, %s -> %s", l.op, r.op, d);
	else if (strcmp(kind, "-") == 0) emit("Subtract %s From %s -> %s", r.op, l.op, d);
	else if (strcmp(kind, "*") == 0) emit("Multiply %s, %s -> %s", l.op, r.op, d);
	else if (strcmp(kind, "/") == 0) emit("Divide %s By %s -> %s", l.op, r.op, d);
	else if (strcmp(kind, "%") == 0) emit("Modulo %s By %s -> %s", l.op, r.op, d);
	else if (strcmp(kind, "&") == 0) emit("And %s, %s -> %s", l.op, r.op, d);
	else if (strcmp(kind, "|") == 0) emit("Or %s, %s -> %s", l.op, r.op, d);
	else if (strcmp(kind, "^") == 0) emit("Xor %s, %s -> %s", l.op, r.op, d);
	else if (strcmp(kind, "<<") == 0) emit("Shift Left %s By %s -> %s", l.op, r.op, d);
	else if (strcmp(kind, ">>") == 0) emit("Shift %s %s By %s -> %s", rt.uns ? "Right" : "ArithmeticRight", l.op, r.op, d);
	else fail("internal error: operator %s", op);
	return reg_val(rt, d);
}

Val do_compare (const char *op, Val l, Val r) {
	Val v;
	int fl = 0;

	if (lenient_convert) {
		Type wt = mkt(B_WORD);

		l = mat(l);
		r = mat(r);
		/* ISO: a bool beside an integer is compared as a word */
		if (is_boolt(l.type) && is_intlike(r.type)) l = do_cast(l, wt);
		else if (is_boolt(r.type) && is_intlike(l.type)) r = do_cast(r, wt);
		/* ISO: a pointer may be compared with a constant 0 */
		if (is_ptrt(l.type) && is_zero_lit(r)) r = reg_val(mkt(B_NULL), "Null");
		else if (is_ptrt(r.type) && is_zero_lit(l)) l = reg_val(mkt(B_NULL), "Null");
		/* ISO: a void pointer may be compared with any object pointer */
		if (is_ptrt(l.type) && is_ptrt(r.type) && (is_voidp(l.type) || is_voidp(r.type)) &&
		    strcmp(irtype(l.type), irtype(r.type)) != 0)
			r = do_cast(r, l.type);
	}
	if (extra_lenient_convert) {
		Type wt = mkt(B_WORD);

		l = mat(l);
		r = mat(r);
		/* a bool beside a pointer is compared as a word */
		if (is_boolt(l.type) && (is_ptrt(r.type) || is_nullt(r.type))) l = do_cast(l, wt);
		if (is_boolt(r.type) && (is_ptrt(l.type) || is_nullt(l.type))) r = do_cast(r, wt);
		/* an integer beside a pointer is compared as that pointer */
		if (is_ptrt(l.type) && is_intlike(r.type)) r = do_cast(r, l.type);
		else if (is_ptrt(r.type) && is_intlike(l.type)) l = do_cast(l, r.type);
		/* two different pointer types are compared as the left one */
		else if (is_ptrt(l.type) && is_ptrt(r.type) && strcmp(irtype(l.type), irtype(r.type)) != 0)
			r = do_cast(r, l.type);
	}
	if (is_num(l.type) && is_num(r.type) && (is_dbl(l.type) || is_dbl(r.type))) {
		Type dt = mkt(B_DOUBLE);

		l = implicit(l, dt, "comparison");
		r = implicit(r, dt, "comparison");
		fl = 1;
	} else if (is_arith(l.type) && is_arith(r.type) && (val_is_d(l) || val_is_d(r))) {
		l = to_dword(l);
		r = to_dword(r);
		l = uns_lit(l, r);
		r = uns_lit(r, l);
		if (l.kind == V_LIT && r.kind == V_LIT) {
			char *t = new_temp(mkt(B_DWORD));

			emit("Move %s -> %s", l.op, t);
			l = reg_val(mkt(B_DWORD), t);
		}
	} else if (is_intlike(l.type) && is_intlike(r.type)) {
		l = to_word(l);
		r = to_word(r);
		l = uns_lit(l, r);
		r = uns_lit(r, l);
	} else if ((is_ptrt(l.type) || is_nullt(l.type)) && (is_ptrt(r.type) || is_nullt(r.type))) {
		if (!is_nullt(l.type) && !is_nullt(r.type) && strcmp(irtype(l.type), irtype(r.type)) != 0)
			fail("cannot compare %s with %s (cast one side)", tstr(l.type), tstr(r.type));
	} else if (is_boolt(l.type) && is_boolt(r.type)) {
		if (strcmp(op, "==") != 0 && strcmp(op, "!=") != 0) fail("bools only support == and !=");
	} else {
		fail("cannot compare %s with %s", tstr(l.type), tstr(r.type));
	}
	memset(&v, 0, sizeof v);
	v.kind = V_CMP;
	v.type = mkt(B_BOOL);
	v.cmp = op;
	v.fcmp = fl;
	snprintf(v.a, sizeof v.a, "%s", l.op);
	snprintf(v.b, sizeof v.b, "%s", r.op);
	return v;
}

Val make_not_plain (Val v);

Val make_not (Val v) {
	Val r;

	v = rv(v);
	r = make_not_plain(v);
	r.logic = v.logic;
	r.negated = !v.negated;
	return r;
}

Val make_not_plain (Val v) {
	v = rv(v);
	if (v.kind == V_CMP) { v.cmp = inv_of(v); return v; }
	{
		Val r;
		const char *zero;

		if (is_boolt(v.type)) zero = "False";
		else if (is_arith(v.type)) zero = "0";
		else if (is_dbl(v.type)) zero = DZERO;
		else if (is_ptrt(v.type) || is_nullt(v.type)) zero = "Null";
		else fail("cannot apply '!' to %s", tstr(v.type));
		memset(&r, 0, sizeof r);
		r.fcmp = is_dbl(v.type);
		r.kind = V_CMP;
		r.type = mkt(B_BOOL);
		r.cmp = "==";
		snprintf(r.a, sizeof r.a, "%s", v.op);
		snprintf(r.b, sizeof r.b, "%s", zero);
		return r;
	}
}

/* write a condition's truth value into dest */
void bool_into (Val v, const char *dest) {
	v = rv(v);
	if (v.kind == V_CMP) emit("Compare %s %s %s -> %s", v.a, v.cmp, v.b, dest);
	else if (is_boolt(v.type)) emit("Move %s -> %s", v.op, dest);
	else if (is_arith(v.type)) emit("Compare %s != 0 -> %s", v.op, dest);
	else if (is_dbl(v.type)) emit("Compare %s != %s -> %s", v.op, DZERO, dest);
	else if (is_ptrt(v.type) || is_nullt(v.type)) emit("Compare %s != Null -> %s", v.op, dest);
	else fail("cannot use %s as a condition", tstr(v.type));
}

/* is l's Boolean form still the last thing in the function body? */
int logic_is_last (const Logic *l) {
	unsigned long n = strlen(l->text);

	return F->body.len >= n && l->from == F->body.len - n &&
		memcmp(F->body.s + l->from, l->text, n) == 0;
}

/* short circuit straight to jumps; the Boolean form has been cut off */
void branch_logic (Val v, int on_true, const char *label) {
	Logic *l = v.logic;
	char *skip = NULL;

	if (!l) {
		branch_plain(v, on_true, label);
		return;
	}
	if (v.negated) on_true = !on_true;
	/* false && .. and true || .. are settled by the left side alone */
	if (on_true == l->isor) {
		branch_logic(l->l, on_true, label);
	} else {
		skip = new_label();
		branch_logic(l->l, !on_true, skip);
	}
	bputs(&F->body, l->rcode);
	branch_logic(l->r, on_true, label);
	if (skip) place_label(skip);
}

/* jump to label when the condition is true (on_true) or false */
void branch (Val v, int on_true, const char *label) {
	if (v.logic && logic_is_last(v.logic)) {
		F->body.len = v.logic->from;
		F->body.s[F->body.len] = 0;
		branch_logic(v, on_true, label);
		return;
	}
	branch_plain(v, on_true, label);
}

void branch_plain (Val v, int on_true, const char *label) {
	v = rv(v);
	if (v.kind == V_CMP) emit("Goto %s If %s %s %s", label, v.a, on_true ? v.cmp : inv_of(v), v.b);
	else if (is_boolt(v.type)) emit("Goto %s If %s == %s", label, v.op, on_true ? "True" : "False");
	else if (is_arith(v.type)) emit("Goto %s If %s %s 0", label, v.op, on_true ? "!=" : "==");
	else if (is_dbl(v.type)) emit("Goto %s If %s %s %s", label, v.op, on_true ? "!=" : "==", DZERO);
	else if (is_ptrt(v.type) || is_nullt(v.type)) emit("Goto %s If %s %s Null", label, v.op, on_true ? "!=" : "==");
	else fail("cannot use %s as a condition", tstr(v.type));
}

/* expressions and such */
Val string_literal (const char *s, unsigned long n) {
	char *name = xsprintf(".str%d", nstr++);
	Type t = mkt(B_BYTE);
	Val v;
	unsigned long i;

	t.bconst = 1;
	t = pointer_to(t);
	t.tconst = 1;
	bprintf(&gdefs, "Define Constant Byte Pointer %s\n", name);
	bputs(&initfn.body, "\t\"");
	for (i = 0; i <= n; i++) {
		unsigned char c = (unsigned char)s[i];

		if (c == '\\') bputs(&initfn.body, "\\\\");
		else if (c == '"') bputs(&initfn.body, "\\\"");
		else if (c == '\n') bputs(&initfn.body, "\\n");
		else if (c == '\r') bputs(&initfn.body, "\\r");
		else if (c == '\t') bputs(&initfn.body, "\\t");
		else if (c == 0) bputs(&initfn.body, "\\0");
		else if (c < 32 || c > 126) bprintf(&initfn.body, "\\x%02X", c);
		else bputc(&initfn.body, (char)c);
	}
	bprintf(&initfn.body, "\" -> %s\n", name);
	v = reg_val(t, name);
	v.aligned = 1;
	return v;
}

Val variadic_arg (Val v) {
	v = mat(v);
	if (is_aggt(v.type)) fail("cannot pass a %s as a variable argument; pass a pointer to it", agg_name(v.type.agg));
	if (val_is_d(v) && v.kind == V_LIT) {
		char *t = new_temp(mkt(B_DWORD));

		v = to_dword(v);
		emit("Move %s -> %s", v.op, t);
		return reg_val(mkt(B_DWORD), t);
	}
	return v;
}

char *parse_args (Sym *f) {
	Buf b = {0};
	int n = 0;

	if (!is_p(")")) {
		do {
			Val a;

			if (n >= f->nparams && !f->variadic) fail("too many arguments to '%s'", f->name);
			if (n < f->nparams) a = implicit(parse_expr(), f->params[n], "argument");
			else a = variadic_arg(parse_expr());
			bprintf(&b, "%s%s", n ? ", " : "", a.op);
			n++;
		} while (accept_p(","));
	}
	expect_p(")");
	if (n < f->nparams)
		fail("too few arguments to '%s' (%s%d needed)", f->name, f->variadic ? "at least " : "", f->nparams);
	return xstrdup(bstr(&b));
}

/* dests[i] NULL means discard */
void emit_call (Sym *f, const char *args, char **dests, int nd) {
	Buf b = {0};
	int i;

	bprintf(&b, "Call Function %s (%s)", f->name, args);
	for (i = 0; i < nd; i++) bprintf(&b, "%s%s", i ? ", " : " -> ", dests[i] ? dests[i] : "_");
	emit("%s", bstr(&b));
}

/* the type of a pointer to this function */
Type fnptr_of (Sym *f) {
	Sym *sig = xmalloc(sizeof *sig);
	Type t = mkt(B_FUNC);

	*sig = *f;
	snprintf(sig->name, sizeof sig->name, "function pointer");
	sig->kind = S_FUNC;
	sig->defined = 0;
	t.ptr = 1;
	t.fn = sig;
	return t;
}

/* a function's name used as a value: its address */
Val func_addr_val (Sym *f) {
	Type t = fnptr_of(f);
	char *tmp = new_temp(t);

	emit("Address Function %s -> %s", f->name, tmp);
	return reg_val(t, tmp);
}

/* a call through a function pointer. The IR carries the signature, since there is no function to look it up in */
void emit_call_ptr (Sym *sig, const char *fp, const char *args, char **dests, int nd) {
	Buf b = {0};
	int i;

	bprintf(&b, "Call Pointer %s (%s) (%s) (%s)", fp, type_list(sig->rets, sig->nrets), param_list(sig), args);
	if (nd > 0) {
		bputs(&b, " -> ");
		for (i = 0; i < nd; i++) bprintf(&b, "%s%s", i ? ", " : "", dests[i] ? dests[i] : "_");
	}
	emit("%s", bstr(&b));
}

/* fp (...): the "(" is the next token */
Val parse_ptr_call (Val fp) {
	Sym *sig;
	char *args;

	fp = mat(fp);
	if (!is_fnptr(fp.type)) fail("cannot call %s", tstr(fp.type));
	sig = fp.type.fn;
	expect_p("(");
	args = parse_args(sig);
	if (sig->nrets == 0) {
		emit_call_ptr(sig, fp.op, args, NULL, 0);
		return reg_val(mkt(B_VOID), "");
	}
	if (sig->nrets > 1) fail("a call through a function pointer can return only one value");
	{
		char *t = new_temp(sig->rets[0]);

		emit_call_ptr(sig, fp.op, args, &t, 1);
		return reg_val(sig->rets[0], t);
	}
}

Sym *peek_whole_call (int nd) {
	Tok *t = cur(), *after;
	Sym *f;
	int close;

	if (t->kind != T_IDENT || !tok_is_p(peekn(1), "(")) return NULL;
	f = lookup(t->text);
	if (!f || f->kind != S_FUNC) return NULL;
	if (nd >= 0 && f->nrets != nd) return NULL;
	close = match_paren(tp + 1);
	if (close < 0 || close + 1 >= ntoks) return NULL;
	after = &toks[close + 1];
	if (tok_is_p(after, ";") || tok_is_p(after, ")")) return f;
	return NULL;
}

Val parse_call_expr (Sym *f) {
	char *args;

	advance();
	expect_p("(");
	args = parse_args(f);
	if (f->nrets == 0) {
		emit_call(f, args, NULL, 0);
		return reg_val(mkt(B_VOID), "");
	}
	if (f->nrets > 1) fail("'%s' returns %d values; use 'a, b = %s(...)'", f->name, f->nrets, f->name);
	{
		char *t = new_temp(f->rets[0]);

		emit_call(f, args, &t, 1);
		return reg_val(f->rets[0], t);
	}
}

int is_va_builtin (const char *name) {
	return !strcmp(name, "va_start") || !strcmp(name, "va_arg") || !strcmp(name, "va_end") ||
		!strcmp(name, "va_copy") || !strcmp(name, "va_left");
}

/* the IR operand holding the address of a va_list, given the list or a pointer to it */
char *va_list_addr (Val v, const char *who) {
	Type t = v.type;

	if (v.kind == V_MEM && is_aggt(t)) {
		if (t.agg && !strcmp(t.agg->tag, "__va_list")) return xstrdup(v.op);
	} else {
		v = rv(v);
		t = v.type;
		if (t.ptr == 1 && t.base == B_AGG && t.agg && !strcmp(t.agg->tag, "__va_list")) return xstrdup(v.op);
	}
	fail("%s needs a va_list (from <stdarg.h>), not %s", who, tstr(t));
}

Sym *va_helper (const char *name) {
	Sym *f = lookup(name);

	if (!f || f->kind != S_FUNC) fail("the va_ macros need #include <stdarg.h>");
	return f;
}

Val parse_va_builtin (const char *name) {
	Val r = reg_val(mkt(B_VOID), "");
	char *ap;

	advance();
	expect_p("(");
	ap = va_list_addr(parse_expr(), name);
	if (!strcmp(name, "va_start")) {
		if (!F->variadic) fail("va_start in a function that does not take '...'");
		if (accept_p(",")) parse_expr();	/* the last named parameter: not needed */
		emit("VaStart %s", ap);
	} else if (!strcmp(name, "va_end")) {
		/* nothing to give back: unread arguments are dropped when the function returns */
	} else if (!strcmp(name, "va_copy")) {
		expect_p(",");
		emit_call(va_helper("__va_copy"), xsprintf("%s, %s", ap, va_list_addr(parse_expr(), name)), NULL, 0);
	} else {
		int left = !strcmp(name, "va_left");
		Sym *h = va_helper(left ? "__va_left" : "__va_arg");
		char *t = new_temp(h->rets[0]);
		Type to = mkt(B_WORD);
		int typed = 0;

		if (!left && accept_p(",")) { to = parse_type_full(); typed = 1; }
		emit_call(h, ap, &t, 1);
		r = reg_val(h->rets[0], t);
		if (typed && is_wide(to)) {
			/* the high word was pushed last, so it is read first */
			char *lo = new_temp(h->rets[0]), *hi = new_temp(mkt(B_DWORD)), *res = new_temp(mkt(B_DWORD));

			emit_call(h, ap, &lo, 1);
			r = to_dword(r);
			emit("Shift Left %s By 32 -> %s", r.op, hi);
			r = to_dword(reg_val(h->rets[0], lo));
			emit("Or %s, %s -> %s", hi, r.op, res);
			r = reg_val(mkt(B_DWORD), res);
			if (is_dbl(to)) {		/* the same 64 bits, as a double */
				char *dres = new_temp(mkt(B_DOUBLE));

				emit("Convert %s Into Double Bits -> %s", res, dres);
				r = reg_val(mkt(B_DOUBLE), dres);
			}
		} else if (typed) {
			r = do_cast(r, to);
		}
	}
	expect_p(")");
	return r;
}

Val parse_sizeof (void) {
	Val v;

	advance();
	expect_p("(");
	if (tok_starts_type(cur())) {
		Type t = parse_type_full();

		if (is_voidt(t)) fail("sizeof(void)");
		v = lit_int(type_bytes(t));
	} else {
		/* an expression: work out its type, but throw away whatever code it would make */
		Fn scratch, *saved = F;
		Val e;
		Sym *s;
		int unit, k, digits = 1;

		memset(&scratch, 0, sizeof scratch);
		F = &scratch;
		e = parse_expr();
		F = saved;
		if (e.kind == V_ARR) {
			/* an array variable: its element count may only be known at run time */
			s = e.sym;
			unit = type_bytes(pointee(s->type));
			for (k = 0; s->size[k]; k++) if (!isdigit((unsigned char)s->size[k])) digits = 0;
			if (digits) {
				v = lit_int(atoll(s->size) * unit);
			} else if (unit == 1) {
				v = reg_val(mkt(B_WORD), s->size);
			} else {
				char *t = new_temp(mkt(B_WORD));

				emit("Multiply %s, %d -> %s", s->size, unit, t);
				v = reg_val(mkt(B_WORD), t);
			}
		} else if (e.acount) {
			v = lit_int(e.acount * type_bytes(pointee(e.type)));
		} else if (e.kind == V_CMP || e.kind == V_REG || e.kind == V_MEM || e.kind == V_LIT) {
			if (is_voidt(e.type)) fail("sizeof of an expression with no value");
			v = lit_int(e.kind == V_LIT ? (val_is_d(e) || is_dbl(e.type) ? 8 : 4) : type_bytes(e.type));
		} else {
			fail("sizeof needs a type or an expression");
		}
	}
	expect_p(")");
	return v;
}

/* __sext(w): a word as a dword, sign extended (a plain conversion zero extends)
   __sar(x, n): x shifted right n places, keeping its sign (>> does so only for signed types) */
Val parse_sign_builtin (const char *name) {
	int ext = !strcmp(name, "__sext");
	Val x, n, r;
	char *t;

	advance();
	expect_p("(");
	x = mat(parse_expr());
	if (!is_arith(x.type)) fail("%s needs a number, not %s", name, tstr(x.type));
	if (ext) {
		if (val_is_d(x)) fail("__sext extends a word, which this already is not");
		x = to_word(x);
		expect_p(")");
		if (x.kind == V_LIT) {
			r = lit_int((long long)(int)(unsigned)x.lit);
			r.type = mkt(B_DWORD);
			return r;
		}
		t = new_temp(mkt(B_DWORD));
		emit("Convert %s Into DWord Signed -> %s", x.op, t);
		return reg_val(mkt(B_DWORD), t);
	}
	expect_p(",");
	n = mat(parse_expr());
	if (!is_arith(n.type)) fail("%s needs a number for the count, not %s", name, tstr(n.type));
	expect_p(")");
	if (val_is_d(x)) {
		x = to_dword(x);
		if (!is_dwt(n.type)) n = to_word(n);
		r = reg_val(mkt(B_DWORD), new_temp(mkt(B_DWORD)));
	} else {
		x = to_word(x);
		n = to_word(n);
		r = reg_val(mkt(B_WORD), new_temp(mkt(B_WORD)));
	}
	emit("Shift ArithmeticRight %s By %s -> %s", x.op, n.op, r.op);
	return r;
}

/* __sitod(x): a signed byte, word or dword as a double (a plain conversion treats it as unsigned)
   __dtosw(d), __dtosd(d): a double as a signed word, or dword (a plain cast gives an unsigned one) */
Val parse_dbl_builtin (const char *name) {
	Val x;

	advance();
	expect_p("(");
	x = mat(parse_expr());
	expect_p(")");
	if (!strcmp(name, "__sitod")) {
		if (!is_arith(x.type)) fail("%s needs an integer, not %s", name, tstr(x.type));
		return to_double(x, 1);
	}
	if (!is_dbl(x.type)) fail("%s needs a double, not %s", name, tstr(x.type));
	return from_double(x, mkt(!strcmp(name, "__dtosw") ? B_WORD : B_DWORD), 1);
}

int is_dbl_builtin (const char *name) {
	return !strcmp(name, "__sitod") || !strcmp(name, "__dtosw") || !strcmp(name, "__dtosd");
}

Val parse_primary (void) {
	Tok *t = cur();
	Val v;

	if (t->kind == T_FLOAT) {
		advance();
		return lit_dbl(t->num);
	}
	if (t->kind == T_NUM) {
		advance();
		v = lit_int((long long)t->num);
		if (t->num > 0xFFFFFFFFULL) v.wide = 1;	/* 0xFFFFFFFFFFFFFFFF reads as -1 here, but is not a word */
		if (t->num > 0x7FFFFFFFFFFFFFFFULL) v.big = 1;	/* ... and it is really 2^64 more than that */
		if (t->suf) {
			v.type = mkt((t->suf & SUF_LL) || v.wide ? B_DWORD : B_WORD);
			v.type.uns = (t->suf & SUF_U) != 0;
		}
		return v;
	}
	if ((!strcmp(t->text, "__sext") || !strcmp(t->text, "__sar")) && t->kind == T_IDENT && tok_is_p(peekn(1), "("))
		return parse_sign_builtin(t->text);
	if (t->kind == T_IDENT && is_dbl_builtin(t->text) && tok_is_p(peekn(1), "("))
		return parse_dbl_builtin(t->text);
	if (t->kind == T_STR) {
		advance();
		return string_literal(t->str, t->slen);
	}
	if (t->kind == T_IDENT && strcmp(t->text, "__func__") == 0) {
		if (!F || !F->name) fail("'__func__' can only be used inside a function");
		advance();
		if (!F->funcstr) {
			F->funcstr = xstrdup(string_literal(F->name, strlen(F->name)).op);
		}
		{
			Type st = mkt(B_BYTE);

			st.bconst = 1;
			st = pointer_to(st);
			st.tconst = 1;
			v = reg_val(st, F->funcstr);
			v.aligned = 1;
			return v;
		}
	}
	if (is_p("(")) {
		advance();
		if (tok_starts_type(cur())) {
			Type to = parse_type_full();

			expect_p(")");
			return do_cast(parse_unary(), to);
		}
		v = parse_full();
		expect_p(")");
		return v;
	}
	if (t->kind == T_IDENT) {
		Sym *s;

		if (strcmp(t->text, "true") == 0 || strcmp(t->text, "false") == 0) {
			int yes = t->text[0] == 't';

			advance();
			return reg_val(mkt(B_BOOL), yes ? "True" : "False");
		}
		if (strcmp(t->text, "null") == 0) {
			advance();
			v = reg_val(mkt(B_NULL), "Null");
			return v;
		}
		if (strcmp(t->text, "sizeof") == 0) return parse_sizeof();
		if (is_va_builtin(t->text) && tok_is_p(peekn(1), "(")) return parse_va_builtin(t->text);
		if (strcmp(t->text, "_") == 0 && !lookup("_")) {
			advance();
			memset(&v, 0, sizeof v);
			v.kind = V_REG;
			v.discard = 1;
			return v;
		}
		if (is_reserved(t->text)) fail("unexpected '%s'", t->text);
		s = typename_at((int)(t - toks), NULL);
		if (s) fail("'%s' is a type, not a value", s->name);
		s = lookup(t->text);
		if (!s) fail("undeclared identifier '%s'", t->text);
		if (tok_is_p(peekn(1), "(")) {
			/* a function pointer variable is called by parse_postfix, once it has the variable */
			if (s->kind != S_FUNC && !(s->kind == S_VAR && is_fnptr(s->type))) fail("'%s' is not a function", s->name);
			if (s->kind == S_FUNC) return parse_call_expr(s);
		}
		advance();
		if (s->kind == S_FUNC) return func_addr_val(s);
		if (s->kind == S_CONST) return lit_int(s->cval);
		v = reg_val(s->type, s->ir);
		v.sym = s;
		if (s->kind == S_ARR) { v.kind = V_ARR; v.aligned = 1; }
		else if (is_aggt(s->type) || s->boxed) { v.kind = V_MEM; v.aligned = 1; }	/* the variable holds the address of its storage */
		else v.isvar = 1;
		return v;
	}
	fail("unexpected token in expression");
}

Val parse_index (Val base, Val idx) {
	Val v;
	long long len;

	base = rv(base);
	if (!is_ptrt(base.type)) fail("cannot index %s", tstr(base.type));
	if (is_voidp(base.type)) fail("cannot index a void pointer");
	idx = implicit(idx, mkt(B_WORD), "index");
	if (base.type.rank) {
		/* the result is a smaller array, which decays to a pointer at once */
		len = row_len(base.type);
		if (idx.kind == V_LIT && idx.lit == 0) v = base;
		else {
			v = ptr_offset(base, idx, 0, NULL);
			v.aligned = type_bytes(pointee(base.type)) >= 4;
		}
		v.isvar = 0;
		v.sym = NULL;
		v.acount = len;		/* for sizeof */
		v.type.rank--;
		memmove(v.type.dim, v.type.dim + 1, (unsigned long)v.type.rank * sizeof *v.type.dim);
		return v;
	}
	memset(&v, 0, sizeof v);
	v.kind = V_MEM;
	v.type = pointee(base.type);
	if (idx.kind == V_LIT && idx.lit == 0) {
		snprintf(v.op, sizeof v.op, "%s", base.op);
		v.aligned = base.aligned;
	} else {
		Val q = ptr_offset(base, idx, 0, NULL);

		snprintf(v.op, sizeof v.op, "%s", q.op);
	}
	return v;
}

Val incdec_value (Val lv, int inc, int post) {
	const char *name = inc ? "++" : "--";
	const char *op = inc ? "+" : "-";
	Val old, res;

	if (lv.kind == V_ARR) fail("cannot apply '%s' to array '%s'", name, lv.sym->name);
	if (!(lv.kind == V_REG && lv.isvar) && lv.kind != V_MEM)
		fail("operand of '%s' must be a variable, a[i], *p or a member", name);
	if (!is_arith(lv.type) && !is_ptrt(lv.type)) fail("cannot apply '%s' to %s", name, tstr(lv.type));
	if (lv.kind == V_REG) {
		if (post) {
			char *t = new_temp(lv.type);

			emit("Move %s -> %s", lv.op, t);
			compound_assign(lv, op, lit_int(1));
			return reg_val(lv.type, t);
		}
		compound_assign(lv, op, lit_int(1));
		return reg_val(lv.type, lv.op);
	}
	old = rv(lv);
	res = implicit(do_arith(op, old, lit_int(1), NULL), lv.type, "assignment");
	store_lvalue(lv, res);
	return post ? old : res;
}

int last_call;		/* the expression just parsed ended in a call through a function pointer */

Val parse_postfix (int top) {
	Val v = parse_primary();
	int called = 0;

	for (;;) {
		if (is_p("[")) {
			Val idx;

			advance();
			idx = parse_full();
			expect_p("]");
			v = parse_index(v, idx);
			called = 0;
		} else if (is_p(".") || is_p("->")) {
			int arrow = is_p("->");
			char *name;

			advance();
			name = expect_ident();
			v = parse_member(v, name, arrow);
			called = 0;
		} else if (is_p("(") && v.kind != V_ARR && is_fnptr(v.type)) {
			v = parse_ptr_call(v);
			called = 1;
		} else if (!top && (is_p("++") || is_p("--"))) {
			int inc = is_p("++");

			advance();
			v = incdec_value(v, inc, 1);
			called = 0;
		} else break;
	}
	last_call = called;
	return v;
}

Val parse_unary_ex (int top) {
	Val v;

	if (is_p("-")) {
		advance();
		v = mat(parse_unary());
		if (is_dbl(v.type)) {
			char *t;

			if (v.kind == V_LIT) return lit_dbl((unsigned long long)v.lit ^ 0x8000000000000000ULL);
			t = new_temp(mkt(B_DOUBLE));
			emit("Negate %s -> %s", v.op, t);
			return reg_val(mkt(B_DOUBLE), t);
		}
		if (!is_arith(v.type)) fail("cannot negate %s", tstr(v.type));
		if (v.kind == V_LIT) {
			Val r = lit_int(-v.lit);

			if (is_dwt(v.type)) r.type = v.type;
			return r;
		}
		if (is_dwt(v.type)) {
			Type rt = mkt_s(B_DWORD, v.type);
			char *t = new_temp(rt);

			emit("Negate %s -> %s", v.op, t);
			return reg_val(rt, t);
		}
		{
			Type rt = mkt_s(B_WORD, v.type);
			char *t = new_temp(rt);

			v = to_word(v);
			emit("Negate %s -> %s", v.op, t);
			return reg_val(rt, t);
		}
	}
	if (is_p("~")) {
		char *t;

		advance();
		v = mat(parse_unary());
		if (val_is_d(v)) {
			if (v.kind == V_LIT) {
				Val r = lit_int(~v.lit);

				r.type = mkt(B_DWORD);
				return r;
			}
			t = new_temp(mkt_s(B_DWORD, v.type));
			emit("Not %s -> %s", v.op, t);
			return reg_val(mkt_s(B_DWORD, v.type), t);
		}
		v = to_word(v);
		if (!is_intlike(v.type)) fail("cannot apply '~' to %s", tstr(v.type));
		t = new_temp(mkt_s(B_WORD, v.type));
		emit("Not %s -> %s", v.op, t);
		return reg_val(mkt_s(B_WORD, v.type), t);
	}
	if (is_p("!")) {
		advance();
		return make_not(parse_unary());
	}
	if (is_p("*")) {
		advance();
		v = rv(parse_unary());
		if (!is_ptrt(v.type)) fail("cannot dereference %s", tstr(v.type));
		if (is_fnptr(v.type)) return v;		/* *fp is the function, which becomes its address again */
		if (is_voidp(v.type)) fail("cannot dereference a void pointer");
		if (v.type.rank) return parse_index(v, lit_int(0));
		v.kind = V_MEM;
		v.type = pointee(v.type);
		v.isvar = 0;
		return v;
	}
	if (is_p("&")) {
		Val r;

		advance();
		if (cur()->kind == T_IDENT && !tok_is_p(peekn(1), "(")) {
			Sym *fs = lookup(cur()->text);

			if (fs && fs->kind == S_FUNC) {
				advance();
				return func_addr_val(fs);
			}
		}
		v = parse_unary();
		if (v.kind != V_MEM) fail("cannot take the address of this expression (only variables, a[i], *p and members)");
		r = reg_val(pointer_to(v.type), v.op);
		r.aligned = v.aligned;
		return r;
	}
	if (is_p("++") || is_p("--")) {
		int inc = is_p("++");

		advance();
		return incdec_value(parse_unary(), inc, 0);
	}
	return parse_postfix(top);
}

Val parse_unary (void) { return parse_unary_ex(0); }

int binary_prec (const char **opname) {
	int i;

	if (cur()->kind != T_PUNCT) return 0;
	for (i = 0; tab[i].op; i++)
		if (strcmp(cur()->text, tab[i].op) == 0) { *opname = tab[i].op; return tab[i].prec; }
	return 0;
}

Val parse_binary (int minprec) {
	Val lhs = parse_unary();

	for (;;) {
		const char *op = NULL;
		int prec = binary_prec(&op);

		if (prec == 0 || prec < minprec) break;
		advance();
		if (strcmp(op, "&&") == 0 || strcmp(op, "||") == 0) {
			char *r = new_temp(mkt(B_BOOL)), *end = new_label();
			Logic *l = xmalloc(sizeof *l);
			unsigned long rstart, rend;

			l->isor = op[0] == '|';
			if (lhs.logic && logic_is_last(lhs.logic)) {
				l->from = lhs.logic->from;
			} else {
				lhs = rv(lhs);
				lhs.logic = NULL;
				l->from = F->body.len;
			}
			l->l = lhs;
			bool_into(lhs, r);
			emit("Goto %s If %s == %s", end, r, l->isor ? "True" : "False");
			rstart = F->body.len;
			l->r = rv(parse_binary(prec + 1));
			if (l->r.logic && logic_is_last(l->r.logic)) rend = l->r.logic->from;
			else { l->r.logic = NULL; rend = F->body.len; }
			l->rcode = xmalloc(rend - rstart + 1);
			memcpy(l->rcode, F->body.s + rstart, rend - rstart);
			l->rcode[rend - rstart] = 0;
			bool_into(l->r, r);
			place_label(end);
			l->text = xmalloc(F->body.len - l->from + 1);
			memcpy(l->text, F->body.s + l->from, F->body.len - l->from);
			l->text[F->body.len - l->from] = 0;
			lhs = reg_val(mkt(B_BOOL), r);
			lhs.logic = l;
			continue;
		}
		{
			Val l = mat(lhs), r = mat(parse_binary(prec + 1));

			if (strcmp(op, "==") == 0 || strcmp(op, "!=") == 0 || strcmp(op, "<") == 0 ||
				strcmp(op, "<=") == 0 || strcmp(op, ">") == 0 || strcmp(op, ">=") == 0)
				lhs = do_compare(op, l, r);
			else
				lhs = do_arith(op, l, r, NULL);
		}
	}
	return lhs;
}

/* Remove the IR emitted since "from" and return it, so that it can be put back later */
char *cut_code (unsigned long from) {
	char *s = xmalloc(F->body.len - from + 1);

	memcpy(s, F->body.s + from, F->body.len - from);
	s[F->body.len - from] = 0;
	F->body.len = from;
	F->body.s[from] = 0;
	return s;
}

/* The type of "c ? a : b" */
Type cond_type (Val a, Val b) {
	Type ta = a.type, tb = b.type;

	if (is_aggt(ta) || is_aggt(tb)) fail("'?:' cannot yield a struct or a union (use pointers to them)");
	if (is_num(ta) && is_num(tb)) {
		if (is_dbl(ta) || is_dbl(tb)) return mkt(B_DOUBLE);
		if (is_dwt(ta) || is_dwt(tb)) return mkt(B_DWORD);
		return mkt(B_WORD);
	}
	if (is_boolt(ta) && is_boolt(tb)) return ta;
	if (is_ptrt(ta) && is_ptrt(tb)) {
		if (same_type(ta, tb)) return ta.bconst ? ta : tb;
		if (is_voidp(ta)) return ta;
		if (is_voidp(tb)) return tb;
	}
	if (is_ptrt(ta) && (is_nullt(tb) || is_zero_lit(b))) return ta;
	if (is_ptrt(tb) && (is_nullt(ta) || is_zero_lit(a))) return tb;
	if (is_nullt(ta) && is_nullt(tb)) fail("'?:' with two null operands");
	fail("'?:' operands have different types (%s and %s)", tstr(ta), tstr(tb));
}

Val parse_ternary (void) {
	Val c = parse_binary(1), a, b, ra, rb;
	char *res, *els, *end, *acode, *bcode;
	unsigned long from;
	Type rt;

	if (!accept_p("?")) return c;
	els = new_label();
	end = new_label();
	branch(c, 0, els);
	from = F->body.len;
	a = parse_expr();
	if (!is_voidt(a.type)) a = mat(a);
	acode = cut_code(from);
	expect_p(":");
	b = parse_ternary();
	if (!is_voidt(b.type)) b = mat(b);
	bcode = cut_code(from);
	if (is_voidt(a.type) || is_voidt(b.type)) {
		if (!is_voidt(a.type) || !is_voidt(b.type)) fail("'?:' operands must both have a value or both have none");
		bputs(&F->body, acode);
		emit("Goto %s", end);
		place_label(els);
		bputs(&F->body, bcode);
		place_label(end);
		return a;
	}
	rt = cond_type(a, b);
	res = new_temp(rt);
	bputs(&F->body, acode);
	ra = implicit(a, rt, "'?:' operand");
	emit("Move %s -> %s", ra.op, res);
	emit("Goto %s", end);
	place_label(els);
	bputs(&F->body, bcode);
	rb = implicit(b, rt, "'?:' operand");
	emit("Move %s -> %s", rb.op, res);
	place_label(end);
	return reg_val(rt, res);
}

/* assignment is right associative, and has the value that was stored */
Val parse_expr (void) {
	Val v = parse_ternary(), r;
	Type t;
	char op[4] = "", *tmp;
	unsigned long n;

	if (cur()->kind != T_PUNCT) return v;
	if (!is_p("=")) {
		if (!is_p("+=") && !is_p("-=") && !is_p("*=") && !is_p("/=") && !is_p("%=") &&
		    !is_p("&=") && !is_p("|=") && !is_p("^=") && !is_p("<<=") && !is_p(">>="))
			return v;
		n = strlen(cur()->text) - 1;
		memcpy(op, cur()->text, n);
		op[n] = 0;
	}
	advance();
	if (!(v.kind == V_REG && v.isvar) && v.kind != V_MEM && v.kind != V_ARR)
		fail("expression is not assignable");
	r = parse_expr();

	if (!*op && v.kind == V_MEM && is_aggt(v.type)) {
		agg_copy(v, r);
		return v;
	}
	t = v.type;
	t.tconst = 0;
	if (*op) {
		compound_assign(v, op, r);
		r = mat(v);
	} else {
		r = mat(implicit(r, v.type, "assignment"));
	}
	/* a copy, so that a later assignment in the same expression cannot change it */
	tmp = new_temp(t);
	emit("Move %s -> %s", r.op, tmp);
	r = reg_val(t, tmp);
	if (!*op) store_lvalue(v, r);
	return r;
}

/* a full expression, where ',' is the comma operator (not an argument separator) */
Val parse_full (void) {
	Val v = parse_expr();

	while (accept_p(",")) v = parse_expr();
	return v;
}

long long const_primary (void) {
	Tok *t = cur();

	if (t->kind == T_NUM) {
		if (t->num > 0xFFFFFFFFULL) fail("integer constant does not fit in a word");
		advance();
		return (long long)t->num;
	}
	if (is_p("(")) {
		long long v;

		advance();
		v = const_expr();
		expect_p(")");
		return v;
	}
	if (is_kw("sizeof")) {
		Type ty;

		advance();
		expect_p("(");
		if (!tok_starts_type(cur())) fail("a constant sizeof needs a type");
		ty = parse_type_full();
		expect_p(")");
		if (is_voidt(ty)) fail("sizeof(void)");
		return type_bytes(ty);
	}
	if (t->kind == T_IDENT && !is_reserved(t->text)) {
		Sym *s = lookup(t->text);

		if (s && s->kind == S_CONST) {
			advance();
			return s->cval;
		}
	}
	fail("expected a constant expression");
}

long long const_unary (void) {
	if (accept_p("-")) return -const_unary();
	if (accept_p("~")) return ~const_unary();
	if (accept_p("!")) return !const_unary();
	return const_primary();
}

long long const_binary (int minprec) {
	long long lhs = const_unary();

	for (;;) {
		const char *op = NULL;
		int prec = binary_prec(&op);
		long long rhs;

		if (prec == 0 || prec < minprec) break;
		advance();
		rhs = const_binary(prec + 1);
		if (!strcmp(op, "||")) lhs = lhs || rhs;
		else if (!strcmp(op, "&&")) lhs = lhs && rhs;
		else if (!strcmp(op, "|")) lhs |= rhs;
		else if (!strcmp(op, "^")) lhs ^= rhs;
		else if (!strcmp(op, "&")) lhs &= rhs;
		else if (!strcmp(op, "==")) lhs = lhs == rhs;
		else if (!strcmp(op, "!=")) lhs = lhs != rhs;
		else if (!strcmp(op, "<")) lhs = lhs < rhs;
		else if (!strcmp(op, "<=")) lhs = lhs <= rhs;
		else if (!strcmp(op, ">")) lhs = lhs > rhs;
		else if (!strcmp(op, ">=")) lhs = lhs >= rhs;
		else if (!strcmp(op, "<<") || !strcmp(op, ">>")) {
			if (rhs < 0 || rhs > 31) fail("shift count %lld is out of range in a constant", rhs);
			lhs = op[0] == '<' ? lhs << rhs : lhs >> rhs;
		}
		else if (!strcmp(op, "+")) lhs += rhs;
		else if (!strcmp(op, "-")) lhs -= rhs;
		else if (!strcmp(op, "*")) lhs *= rhs;
		else {
			if (rhs == 0) fail("division by zero in a constant");
			lhs = op[0] == '/' ? lhs / rhs : lhs % rhs;
		}
	}
	return lhs;
}

long long const_expr (void) {
	long long c = const_binary(1), a, b;

	if (!accept_p("?")) return c;
	a = const_expr();
	expect_p(":");
	b = const_expr();
	return c ? a : b;
}

Member *find_member (Agg *a, const char *name) {
	int i;

	for (i = 0; i < a->nmem; i++) if (strcmp(a->mem[i].name, name) == 0) return &a->mem[i];
	return NULL;
}

Agg *agg_new (const char *tag, int isunion) {
	Agg *a = xmalloc(sizeof *a);

	memset(a, 0, sizeof *a);
	snprintf(a->tag, sizeof a->tag, "%s", tag);
	a->isunion = isunion;
	return a;
}

void agg_add (Agg *a, const char *name, Type t, int count) {
	Member *m;
	int size = type_bytes(t);
	int align = (!count && t.ptr == 0 && (t.base == B_BYTE || t.base == B_BOOL)) ? 1 : 4;
	int total, off;

	if (find_member(a, name)) fail("%s already has a member called '%s'", agg_name(a), name);
	if ((long long)size * (count ? count : 1) > 0x3FFFFFFFLL) fail("member '%s' is too big", name);
	total = size * (count ? count : 1);
	off = a->isunion ? 0 : (a->size + align - 1) / align * align;
	if (a->nmem >= a->cmem) {
		a->cmem = a->cmem ? a->cmem * 2 : 8;
		a->mem = xrealloc(a->mem, (unsigned long)a->cmem * sizeof *a->mem);
	}
	m = &a->mem[a->nmem++];
	memset(m, 0, sizeof *m);
	snprintf(m->name, sizeof m->name, "%s", name);
	m->type = t;
	m->offset = off;
	m->count = count;
	if (a->isunion) { if (total > a->size) a->size = total; }
	else a->size = off + total;
}

void parse_agg_body (Agg *a) {
	advance();		/* the { */
	while (!is_p("}")) {
		Type base;

		if (cur()->kind == T_EOF) fail("unterminated %s", agg_name(a));
		parse_base(&base);
		if (is_p(";")) {
			/* a bare "struct t { ... };" inside a body only declares the tag */
			if (!tagged_type) fail("a declaration in %s does not name a member", agg_name(a));
			advance();
			continue;
		}
		do {
			Type t = base;
			char *name;
			int count = 0;

			name = parse_declarator(&t);
			if (is_voidt(t)) fail("member '%s' cannot be void", name);
			if (accept_p("[")) {
				long long n = const_expr();

				if (n <= 0 || n > 0x3FFFFFFFLL) fail("member '%s': array size %lld is not valid", name, n);
				expect_p("]");
				if (is_p("[")) fail("member '%s': multi-dimensional arrays are not supported", name);
				count = (int)n;
			}
			if (is_aggt(t) && !t.agg->complete)
				fail("member '%s' has incomplete type %s (a struct cannot contain itself; use a pointer)", name, agg_name(t.agg));
			agg_add(a, name, t, count);
		} while (accept_p(","));
		expect_p(";");
	}
	advance();		/* the } */
	if (a->nmem == 0) fail("%s has no members", agg_name(a));
	a->size = (a->size + 3) & ~3;
	a->complete = 1;
}

/* struct x, struct x { ... }, struct { ... } and the same for union */
void parse_agg_spec (Type *t) {
	int isunion = is_kw("union");
	char tag[80] = "", name[96];
	Agg *a;
	Sym *s;

	advance();
	if (cur()->kind == T_IDENT && !is_reserved(cur()->text)) {
		snprintf(tag, sizeof tag, "%s", cur()->text);
		advance();
	}
	if (!tag[0]) {
		if (!is_p("{")) fail("expected a tag or '{' after '%s'", isunion ? "union" : "struct");
		a = agg_new("", isunion);
	} else {
		snprintf(name, sizeof name, "%s %s", isunion ? "union" : "struct", tag);
		/* "struct x;" and "struct x {" name a tag of this scope; a bare use finds any visible one */
		s = (is_p("{") || is_p(";")) ? lookup_here(name) : lookup(name);
		if (s && is_p("{") && s->agg->complete) fail("%s is already defined", name);
		if (!s) {
			s = sym_add(name, S_TAG);
			s->agg = agg_new(tag, isunion);
		}
		a = s->agg;
	}
	if (is_p("{")) parse_agg_body(a);
	*t = mkt(B_AGG);
	t->agg = a;
	tagged_type = 1;
}

void parse_enum_body (void) {
	long long next = 0;

	advance();		/* the { */
	if (is_p("}")) fail("an enum needs at least one constant");
	for (;;) {
		char *name = expect_ident();
		Sym *s;

		if (lookup_here(name)) fail("'%s' is already declared in this scope", name);
		if (accept_p("=")) next = const_expr();
		if (next < -2147483648LL || next > 4294967295LL) fail("enum constant '%s' does not fit in a word", name);
		s = sym_add(name, S_CONST);
		s->type = mkt(B_INT);
		s->cval = next++;
		if (!accept_p(",") || is_p("}")) break;
	}
	expect_p("}");
}

int parse_dim (void) {
	Val n;

	n = implicit(parse_expr(), mkt(B_WORD), "array size");
	if (n.kind != V_LIT || n.lit <= 0 || n.lit > (1 << 28))
		fail("this array size must be a positive constant");
	return (int)n.lit;
}

/* "T a[]" and "T a[][3][4]" in a parameter list are pointers to T or to rows */
Type parse_array_param (Type et) {
	Type p = pointer_to(et);

	expect_p("[");
	if (!is_p("]")) parse_dim();	/* the first size says nothing about the type */
	expect_p("]");
	while (accept_p("[")) {
		if (p.rank >= MAXDIM - 1) fail("too many array dimensions");
		p.dim[p.rank++] = parse_dim();
		expect_p("]");
	}
	return p;
}


/* enum x, enum x { ... } and enum { ... }: an enumeration is simply a word */
void parse_enum_spec (Type *t) {
	char tag[80] = "", name[96];
	Sym *s = NULL;

	advance();
	if (cur()->kind == T_IDENT && !is_reserved(cur()->text)) {
		snprintf(tag, sizeof tag, "%s", cur()->text);
		advance();
	}
	if (!tag[0] && !is_p("{")) fail("expected a tag or '{' after 'enum'");
	if (tag[0]) {
		snprintf(name, sizeof name, "enum %s", tag);
		s = is_p("{") ? lookup_here(name) : lookup(name);
		if (is_p("{")) {
			if (s && s->defined) fail("%s is already defined", name);
			if (!s) s = sym_add(name, S_TAG);
		} else if (!s || !s->defined) {
			fail("%s is used before it is defined", name);
		}
	}
	if (is_p("{")) {
		parse_enum_body();
		if (s) s->defined = 1;
	}
	*t = mkt(B_WORD);
	tagged_type = 1;
}

void parse_base1 (Type *t, int *vol) {
	int cnst = 0, nw = 0;
	Sym *td;

	tagged_type = 0;
	while (is_kw("const") || is_kw("volatile")) {
		if (is_kw("const")) cnst = 1;
		else *vol = 1;
		advance();
	}
	if (is_kw("struct") || is_kw("union")) {
		parse_agg_spec(t);
		t->bconst = cnst;
		t->tconst = cnst;
		return;
	}
	if (is_kw("enum")) {
		parse_enum_spec(t);
		t->bconst = cnst;
		t->tconst = cnst;
		return;
	}
	if ((td = typename_at(tp, &nw)) != NULL) {
		*t = td->type;
		while (nw-- > 0) advance();
		/* const applies to the whole aliased type: for "byte *" that is the pointer itself */
		if (cnst) {
			t->tconst = 1;
			if (t->ptr == 0) t->bconst = 1;
		}
		return;
	}
	if (is_kw("signed") || is_kw("unsigned")) {
		int uns = is_kw("unsigned");

		advance();
		if (is_kw("double") || is_kw("bool") || is_kw("void"))
			fail("'%s' cannot be %s", cur()->text, uns ? "unsigned" : "signed");
		if ((td = typename_at(tp, &nw)) != NULL) {	/* a typedef: "unsigned int", "unsigned long long" */
			*t = td->type;
			if (t->ptr || t->agg || !(t->base == B_BYTE || t->base == B_WORD || t->base == B_DWORD))
				fail("'%s' cannot be %s", tstr(td->type), uns ? "unsigned" : "signed");
			while (nw-- > 0) advance();
			cnst |= t->bconst;
		}
		else if (is_kw("dword")) { *t = mkt(B_DWORD); advance(); }
		else if (is_kw("byte")) { *t = mkt(B_BYTE); advance(); }
		else { *t = mkt(B_WORD); if (is_kw("word")) advance(); }
		if (!uns && t->base == B_BYTE) fail("signed byte is not supported (a byte is zero extended)");
		t->uns = uns;
		t->bconst = cnst;
		t->tconst = cnst;
		return;
	}
	if (is_kw("word")) *t = mkt(B_WORD);
	else if (is_kw("dword")) *t = mkt(B_DWORD);
	else if (is_kw("double")) *t = mkt(B_DOUBLE);
	else if (is_kw("byte")) *t = mkt(B_BYTE);
	else if (is_kw("bool")) *t = mkt(B_BOOL);
	else if (is_kw("void")) *t = mkt(B_VOID);
	else fail("expected a type");
	advance();
	t->bconst = cnst;
	t->tconst = cnst;
}

void parse_base (Type *t) {
	int vol = 0;

	parse_base1(t, &vol);
	while (is_kw("volatile")) { vol = 1; advance(); }
	if (vol) {
		t->tvol = 1;
		if (t->ptr == 0) t->bvol = 1;
	}
}

void parse_stars (Type *t) {
	while (accept_p("*")) {
		t->ptr++;
		t->tconst = 0;
		t->tvol = 0;
		while (is_kw("const") || is_kw("volatile")) {
			if (is_kw("const")) t->tconst = 1;
			else t->tvol = 1;
			advance();
		}
	}
}

void parse_fnptr_decl (Type *t, char **name, int named) {
	Sym *sig = xmalloc(sizeof *sig);
	Type ret = *t, ft = mkt(B_FUNC);
	int stars = 0, tc = 0;

	memset(sig, 0, sizeof *sig);
	snprintf(sig->name, sizeof sig->name, "function pointer");
	sig->kind = S_FUNC;
	expect_p("(");
	while (accept_p("*")) {
		stars++;
		tc = 0;
		if (is_kw("const")) { tc = 1; advance(); }
	}
	if (!stars) fail("expected '*' in a function pointer");
	*name = NULL;
	if (cur()->kind == T_IDENT && !is_reserved(cur()->text)) {
		if (!named) fail("unexpected '%s' in a type name", cur()->text);
		*name = expect_ident();
	}
	if (is_p("[")) fail("an array of function pointers needs a typedef: typedef %s (*fp_t)(...); fp_t name[N];", tstr(ret));
	if (!is_p(")")) fail("expected ')' in a function pointer declarator (a function that returns a function pointer needs a typedef)");
	advance();
	if (is_aggt(ret)) fail("a function pointer returns a %s; return a pointer to it instead", agg_name(ret.agg));
	if (!is_p("(")) fail("expected '(' and the parameter types after a function pointer's name");
	advance();
	sig->nrets = is_voidt(ret) ? 0 : 1;
	if (sig->nrets) sig->rets[0] = ret;
	if (!is_p(")")) {
		int n = void_param_words();

		while (n-- > 0) advance();
		if (!is_p(")")) {
			do {
				char *pn;

				if (accept_p("...")) { sig->variadic = 1; break; }
				if (sig->nparams >= MAXPARAM) fail("too many parameters");
				sig->params[sig->nparams] = parse_type_name(&pn);
				if (is_voidt(sig->params[sig->nparams])) fail("parameter cannot be void");
				if (!pn && cur()->kind == T_IDENT && !is_reserved(cur()->text)) advance();	/* a name, which means nothing here */
				if (is_p("[")) sig->params[sig->nparams] = parse_array_param(sig->params[sig->nparams]);
				if (is_aggt(sig->params[sig->nparams]))
					fail("a parameter is a %s; pass a pointer to it instead", agg_name(sig->params[sig->nparams].agg));
				sig->nparams++;
			} while (accept_p(","));
		}
	}
	expect_p(")");
	ft.ptr = stars;
	ft.tconst = tc;
	ft.fn = sig;
	*t = ft;
}

/* a type, and for a parameter the name that may be inside it, as in word (*cb)(word). name may be NULL when the
   caller has no use for one */
Type parse_type_name (char **name) {
	Type t;
	char *n = NULL;

	parse_base(&t);
	parse_stars(&t);
	if (is_p("(") && tok_is_p(peekn(1), "*")) parse_fnptr_decl(&t, &n, name != NULL);
	if (name) *name = n;
	return t;
}

Type parse_type_full (void) {
	return parse_type_name(NULL);
}

/* the rest of a declaration after its base type: the stars and then the name, or a function pointer declarator
   around the name. t is the base type on the way in and the declared type on the way out */
char *parse_declarator (Type *t) {
	parse_stars(t);
	if (is_p("(") && tok_is_p(peekn(1), "*")) {
		char *name;

		parse_fnptr_decl(t, &name, 1);
		if (!name) fail("expected an identifier");
		return name;
	}
	return expect_ident();
}

void parse_typedef (void) {
	Type base;

	advance();		/* typedef */
	parse_base(&base);
	do {
		Type t = base;
		char name[80];
		int len = 0, nw = 0;
		Sym *old, *s;

		parse_stars(&t);
		if (is_p("(") && tok_is_p(peekn(1), "*")) {		/* typedef word (*name)(word); */
			char *fname;

			parse_fnptr_decl(&t, &fname, 1);
			if (!fname) fail("expected a name for the function pointer type");
			snprintf(name, sizeof name, "%s", fname);
			nw = 1;
		} else
		/* the name is every plain identifier up to the , or ; : "unsigned long" is one name */
		while (cur()->kind == T_IDENT && !is_reserved(cur()->text)) {
			int wl = (int)strlen(cur()->text);

			if (nw >= MAXTYPEWORDS) fail("typedef name has too many words (at most %d)", MAXTYPEWORDS);
			if (len + (nw ? 1 : 0) + wl >= (int)sizeof name) fail("typedef name is too long");
			if (nw) name[len++] = ' ';
			memcpy(name + len, cur()->text, (unsigned long)wl);
			len += wl;
			name[len] = 0;
			nw++;
			advance();
		}
		if (nw == 0) fail("expected an identifier");
		if (is_p("[") || is_p("(")) fail("typedef '%s': only plain and pointer types can be aliased", name);
		old = lookup_here(name);
		if (old) {
			/* repeating an identical typedef is harmless; anything else is a clash */
			if (old->kind != S_TYPE) fail("'%s' is already declared in this scope", name);
			if (!same_qtype(old->type, t)) fail("conflicting typedef '%s'", name);
			continue;
		}
		s = sym_add(name, S_TYPE);
		s->type = t;
	} while (accept_p(","));
	expect_p(";");
}

void store_lvalue (Val lhs, Val rhs) {
	if (lhs.kind == V_REG && lhs.isvar) {
		if (lhs.type.tconst) fail("assignment to const variable '%s'", lhs.sym ? lhs.sym->name : "?");
		emit("Move %s -> %s", rhs.op, lhs.op);
	} else if (lhs.kind == V_MEM) {
		if (lhs.type.tconst) fail("assignment to a const object (or through a pointer to const)");
		emit("%sStore %s Into %s", VOL(lhs.type), rhs.op, lhs.op);
	} else if (lhs.kind == V_ARR) {
		fail("cannot assign to array '%s'", lhs.sym->name);
	} else {
		fail("expression is not assignable");
	}
}

Val parse_lvalue (void) {
	Val v = parse_unary_ex(1);

	return v;
}

int direct_dest_ok (Val lhs, Type from) {
	return lhs.kind == V_REG && lhs.isvar && !lhs.type.tconst && same_type(lhs.type, from);
}

/* lhs op= rhs */
void compound_assign (Val lhs, const char *op, Val rhs) {
	Val l, res;
	int shift = !strcmp(op, "<<") || !strcmp(op, ">>");
	int direct = lhs.kind == V_REG && lhs.isvar && !lhs.type.tconst &&
		(lhs.type.ptr > 0 || (lhs.type.base == B_DWORD && lhs.type.ptr == 0) || (lhs.type.base == B_DOUBLE && lhs.type.ptr == 0) ||
		 (lhs.type.base == B_WORD && lhs.type.ptr == 0 && (shift || !val_is_d(rhs))));

	if (lhs.kind == V_ARR) fail("cannot assign to array '%s'", lhs.sym->name);
	if (!(lhs.kind == V_REG && lhs.isvar) && lhs.kind != V_MEM) fail("expression is not assignable");
	l = mat(lhs.kind == V_MEM ? lhs : lhs);
	rhs = mat(rhs);
	/* "w += 1.5" works out a double, which cannot be built in the word w itself */
	if (is_dbl(rhs.type) && !is_dbl(lhs.type)) direct = 0;
	res = do_arith(op, l, rhs, direct ? lhs.op : NULL);
	if (!direct) store_lvalue(lhs, implicit(res, lhs.type, "assignment"));
}

void parse_simple_stmt (void) {
	Sym *cf;
	Val lhs;

	if (cur()->kind == T_IDENT && is_va_builtin(cur()->text) && tok_is_p(peekn(1), "(")) {
		parse_va_builtin(cur()->text);		/* va_start(ap); and friends, used as statements */
		return;
	}
	cf = peek_whole_call(-1);
	if (cf) {
		char *args;

		advance();
		advance();
		args = parse_args(cf);
		emit_call(cf, args, NULL, 0);
		return;
	}
	if (is_p("++") || is_p("--")) {
		int inc = is_p("++");

		advance();
		lhs = parse_lvalue();
		compound_assign(lhs, inc ? "+" : "-", lit_int(1));
		return;
	}

	last_call = 0;
	lhs = parse_lvalue();
	if (last_call && (is_p(";") || is_p(")"))) return;		/* fp(...); */

	if (is_p(",") || is_p("=")) {
		Val lv[MAXRET];
		int nd = 0;

		lv[nd++] = lhs;
		while (accept_p(",")) {
			if (nd >= MAXRET) fail("too many assignment targets");
			lv[nd++] = parse_lvalue();
		}
		expect_p("=");
		if (nd == 1 && lhs.kind == V_MEM && is_aggt(lhs.type)) {
			agg_copy(lhs, parse_expr());
			return;
		}
		{
			Sym *f = peek_whole_call(nd);
			char *dests[MAXRET], *args;
			int i, direct[MAXRET];

			if (f) {
				advance();
				advance();
				args = parse_args(f);
				for (i = 0; i < nd; i++) {
					if (lv[i].discard) { dests[i] = NULL; direct[i] = 1; }
					else if (direct_dest_ok(lv[i], f->rets[i])) { dests[i] = xstrdup(lv[i].op); direct[i] = 1; }
					else { dests[i] = new_temp(f->rets[i]); direct[i] = 0; }
				}
				emit_call(f, args, dests, nd);
				for (i = 0; i < nd; i++)
					if (!direct[i]) store_lvalue(lv[i], implicit(reg_val(f->rets[i], dests[i]), lv[i].type, "assignment"));
				return;
			}
			if (nd > 1) fail("assigning %d values needs a call returning %d values", nd, nd);
			if (lv[0].discard) fail("'_' needs a call returning values");
			store_lvalue(lv[0], implicit(parse_expr(), lv[0].type, "assignment"));
		}
		return;
	}
	if (cur()->kind == T_PUNCT && strlen(cur()->text) >= 2 && cur()->text[strlen(cur()->text) - 1] == '=' &&
		strcmp(cur()->text, "==") != 0 && strcmp(cur()->text, "!=") != 0 &&
		strcmp(cur()->text, "<=") != 0 && strcmp(cur()->text, ">=") != 0) {
		char op[4];
		unsigned long n = strlen(cur()->text) - 1;

		memcpy(op, cur()->text, n);
		op[n] = 0;
		advance();
		compound_assign(lhs, op, parse_expr());
		return;
	}
	if (is_p("++") || is_p("--")) {
		int inc = is_p("++");

		advance();
		compound_assign(lhs, inc ? "+" : "-", lit_int(1));
		return;
	}
	fail("statement is not an assignment or a call");
}

char *new_local (const char *name, Type t, Sym **out, int array) {
	Sym *s;
	char *ir;

	if (lookup_here(name)) fail("'%s' is already declared in this scope", name);
	ir = unique_ir(name);
	s = sym_add(name, array ? S_ARR : S_VAR);
	s->ir = ir;
	s->type = t;
	if (out) *out = s;
	return ir;
}

/* the IR name for a new file scope item; from inside a function it must not clash with a local */
char *global_ir (const char *base) {
	char *n = xstrdup(base);
	int k = 1;

	while (name_used(n)) n = xsprintf("%s.%d", base, k++);
	use_global_name(n);
	return n;
}

/* store the operand val at element idx of the pointer base, whose type is bt */
void store_at (const char *base, Type bt, long long idx, const char *val) {
	const char *q = pointee(bt).tvol ? "Volatile " : "";

	if (idx == 0) {
		emit("%sStore %s Into %s", q, val, base);
	} else {
		char *t = new_temp(bt);

		emit("Offset %s By %lld -> %s", base, idx, t);
		emit("%sStore %s Into %s", q, val, t);
	}
}

/* the array as words; a byte array is converted the first time this is asked */
const char *arr_words (Arr *a) {
	if (a->unit == 4) return a->ir;
	if (!a->words) {
		a->words = new_temp(pointer_to(mkt(B_WORD)));
		emit("Convert %s Into Word Pointer Aligned -> %s", a->ir, a->words);
	}
	return a->words;
}

/* zero the words from up to (not including) to */
void arr_zero (Arr *a, long long from, long long to) {
	Type wp = pointer_to(mkt(B_WORD));
	const char *w;
	long long i;

	if (to <= from) return;
	w = arr_words(a);
	if (to - from <= 4) {
		for (i = from; i < to; i++) store_at(w, wp, i, "0");
	} else {
		char *idx = new_temp(mkt(B_WORD)), *p = new_temp(wp);
		char *top = new_label(), *end = new_label();

		emit("Move %lld -> %s", from, idx);
		place_label(top);
		emit("Goto %s If %s >= %lld", end, idx, to);
		emit("Offset %s By %s -> %s", w, idx, p);
		emit("Store 0 Into %s", p);
		emit("Add %s, 1 -> %s", idx, idx);
		emit("Goto %s", top);
		place_label(end);
	}
}

/* is v a constant that fits a byte (true and false count)? */
int lit_byte (Val v, unsigned *out) {
	if (v.kind == V_LIT) { *out = (unsigned)(v.lit & 0xFF); return 1; }
	if (v.kind == V_REG && is_boolt(v.type)) {
		if (strcmp(v.op, "True") == 0) { *out = 1; return 1; }
		if (strcmp(v.op, "False") == 0) { *out = 0; return 1; }
	}
	return 0;
}

void arr_flush (Arr *a, long long word) {
	store_at(arr_words(a), pointer_to(mkt(B_WORD)), word, xsprintf("%lu", a->pend));
}

/* set element i to v; last says no element after this one is written */
void arr_put (Arr *a, long long i, Val v, int last) {
	unsigned b;
	int pos = (int)(i % 4);

	if (a->unit == 4) {
		store_at(a->ir, a->pt, i, v.op);
		return;
	}
	if (a->unit == 8) {			/* a dword is two words */
		store_at(a->ir, a->pt, i * 2, v.op);
		return;
	}
	if (pos == 0) { a->pend = 0; a->bytewise = 0; }
	if (!a->bytewise && lit_byte(v, &b)) {
		a->pend |= (unsigned long)b << (24 - 8 * pos);
	} else {
		/* the word goes in first, with the constants so far and zeros after them */
		if (!a->bytewise) { arr_flush(a, i / 4); a->bytewise = 1; }
		store_at(a->ir, a->pt, i, v.op);
	}
	if (!a->bytewise && (pos == 3 || last)) arr_flush(a, i / 4);
}

/* the items in the brace list whose first token is the current one: its top level commas */
int count_items (void) {
	int i, depth = 0, n = 0, any = 0;

	for (i = tp; i < ntoks; i++) {
		Tok *t = &toks[i];

		if (t->kind == T_EOF) fail("unterminated initializer");
		if (t->kind == T_PUNCT) {
			const char *x = t->text;

			if (!strcmp(x, "(") || !strcmp(x, "[") || !strcmp(x, "{")) depth++;
			else if (!strcmp(x, ")") || !strcmp(x, "]")) depth--;
			else if (!strcmp(x, "}")) { if (depth == 0) break; depth--; }
			else if (depth == 0 && !strcmp(x, ",")) { n++; any = 0; continue; }
		}
		any = 1;
	}
	return n + any;
}

/* a string as the text of an IR  "text" -> dest  line */
void put_string_init (Buf *b, const char *s, unsigned long n, const char *dest) {
	unsigned long i;

	bputs(b, "\t\"");
	for (i = 0; i <= n; i++) {
		unsigned char c = (unsigned char)s[i];

		if (c == '\\') bputs(b, "\\\\");
		else if (c == '"') bputs(b, "\\\"");
		else if (c == '\n') bputs(b, "\\n");
		else if (c == '\r') bputs(b, "\\r");
		else if (c == '\t') bputs(b, "\\t");
		else if (c == 0) bputs(b, "\\0");
		else if (c < 32 || c > 126) bprintf(b, "\\x%02X", c);
		else bputc(b, (char)c);
	}
	bprintf(b, "\" -> %s\n", dest);
}

/* zero n words from the Word Pointer base */
void zero_words (const char *base, long long n) {
	Type wp = pointer_to(mkt(B_WORD));
	long long i;

	if (n <= 4) {
		for (i = 0; i < n; i++) store_at(base, wp, i, "0");
	} else {
		char *idx = new_temp(mkt(B_WORD)), *p = new_temp(wp);
		char *top = new_label(), *end = new_label();

		emit("Move 0 -> %s", idx);
		place_label(top);
		emit("Goto %s If %s >= %lld", end, idx, n);
		emit("Offset %s By %s -> %s", base, idx, p);
		emit("Store 0 Into %s", p);
		emit("Add %s, 1 -> %s", idx, idx);
		emit("Goto %s", top);
		place_label(end);
	}
}

Val member_val (Val ap, Member *m, int ro) {
	Type mt = m->type, pt;
	int bytewise;
	char *op;
	Val v;

	if (ro) {
		mt.tconst = 1;
		if (mt.ptr == 0) mt.bconst = 1;
	}
	/* bytes and bools are reached through a Byte Pointer, everything else through a Word Pointer */
	bytewise = mt.ptr == 0 && (mt.base == B_BYTE || mt.base == B_BOOL);
	pt = pointer_to(mt);
	if (bytewise) {
		char *b = new_temp(pt);

		emit("Convert %s Into Byte Pointer -> %s", ap.op, b);
		op = b;
		if (m->offset) {
			op = new_temp(pt);
			emit("Offset %s By %d -> %s", b, m->offset, op);
		}
	} else if (m->offset) {
		op = new_temp(pt);
		emit("Offset %s By %d -> %s", ap.op, m->offset / 4, op);
	} else if (is_wide(mt)) {
		op = new_temp(pt);
		emit("Convert %s Into %s -> %s", ap.op, irtype(pt), op);
	} else {
		op = ap.op;
	}
	memset(&v, 0, sizeof v);
	if (m->count) {
		v.kind = V_REG;
		v.type = pt;
		v.acount = m->count;
	} else {
		v.kind = V_MEM;
		v.type = mt;
	}
	snprintf(v.op, sizeof v.op, "%s", op);
	v.aligned = bytewise ? m->offset % 4 == 0 : 1;
	return v;
}

/* base.name and base->name */
Val parse_member (Val base, const char *name, int arrow) {
	Agg *a;
	Member *m;
	Val ap;
	int ro, vo;
	Val v;

	if (arrow) {
		if (base.kind == V_MEM && is_aggt(base.type))
			fail("'->' needs a pointer to a struct or union, but this is a %s itself (use '.')", agg_name(base.type.agg));
		base = rv(base);
		if (!(base.type.ptr == 1 && base.type.base == B_AGG))
			fail("'->' needs a pointer to a struct or union, not %s", tstr(base.type));
		ap = base;
		ro = base.type.bconst;
		vo = base.type.bvol;
	} else {
		if (base.kind != V_MEM || !is_aggt(base.type))
			fail("'.' needs a struct or union, not %s", tstr(base.type));
		ap = reg_val(pointer_to(base.type), base.op);
		ro = base.type.tconst;
		vo = base.type.tvol;
	}
	a = base.type.agg;
	if (!a->complete) fail("%s is incomplete: its members have not been declared yet", agg_name(a));
	m = find_member(a, name);
	if (!m) fail("%s has no member '%s'", agg_name(a), name);
	v = member_val(ap, m, ro);
	if (vo) {		/* a member of a volatile object is volatile */
		v.type.tvol = 1;
		if (v.type.ptr == 0) v.type.bvol = 1;
	}
	return v;
}

/* dst = src for two structs or unions of the same type: a copy, word by word */
void agg_copy (Val dst, Val src) {
	Type wp = pointer_to(mkt(B_WORD));
	Agg *a = dst.type.agg;
	long long words, i;

	if (dst.type.tconst) fail("assignment to a const %s", agg_name(a));
	if (src.kind != V_MEM || !is_aggt(src.type) || src.type.agg != a)
		fail("cannot assign %s to %s", src.kind == V_MEM || src.kind == V_REG ? tstr(src.type) : "this", tstr(dst.type));
	words = a->size / 4;
	if (strcmp(src.op, dst.op) == 0) return;
	if (words <= 8) {
		for (i = 0; i < words; i++) {
			char *w = new_temp(mkt(B_WORD)), *sp = src.op, *dp = dst.op;

			if (i) {
				sp = new_temp(wp);
				emit("Offset %s By %lld -> %s", src.op, i, sp);
				dp = new_temp(wp);
				emit("Offset %s By %lld -> %s", dst.op, i, dp);
			}
			emit("%sLoad %s -> %s", VOL(src.type), sp, w);
			emit("%sStore %s Into %s", VOL(dst.type), w, dp);
		}
	} else {
		char *idx = new_temp(mkt(B_WORD)), *w = new_temp(mkt(B_WORD));
		char *sp = new_temp(wp), *dp = new_temp(wp);
		char *top = new_label(), *end = new_label();

		emit("Move 0 -> %s", idx);
		place_label(top);
		emit("Goto %s If %s >= %lld", end, idx, words);
		emit("Offset %s By %s -> %s", src.op, idx, sp);
		emit("%sLoad %s -> %s", VOL(src.type), sp, w);
		emit("Offset %s By %s -> %s", dst.op, idx, dp);
		emit("%sStore %s Into %s", VOL(dst.type), w, dp);
		emit("Add %s, 1 -> %s", idx, idx);
		emit("Goto %s", top);
		place_label(end);
	}
}

void init_agg (const char *addr, Type at);

void init_into (Val mv) {
	mv.type.tconst = 0;
	if (is_aggt(mv.type)) {
		if (is_p("{")) {
			advance();
			init_agg(mv.op, mv.type);
		} else {
			agg_copy(mv, parse_expr());
		}
	} else {
		if (is_p("{")) fail("braces around a single value are not supported");
		store_lvalue(mv, implicit(parse_expr(), mv.type, "initializer"));
	}
}

void init_array_items (Val arr, long long count, const char *what) {
	long long j = 0;

	if (cur()->kind == T_STR) {
		Tok *str = cur();
		unsigned long i;

		if (!(pointee(arr.type).ptr == 0 && pointee(arr.type).base == B_BYTE))
			fail("'%s': only a byte array can be initialized from a string", what);
		if ((long long)str->slen > count) fail("'%s' has %lld elements but the string has %lu characters", what, count, str->slen);
		advance();
		for (i = 0; i < str->slen; i++) {
			Val e = parse_index(arr, lit_int((long long)i));
			Val c = lit_int((unsigned char)str->str[i]);

			c.type = mkt(B_BYTE);
			e.type.tconst = 0;
			store_lvalue(e, c);
		}
		return;
	}
	expect_p("{");
	while (!is_p("}")) {
		if (j >= count) fail("too many initializers for '%s' (it has %lld elements)", what, count);
		init_into(parse_index(arr, lit_int(j++)));
		if (!accept_p(",")) break;
	}
	expect_p("}");
}

void init_agg (const char *addr, Type at) {
	Agg *a = at.agg;
	Val ap = reg_val(pointer_to(at), addr);
	int i = 0;

	if (!a->complete) fail("%s is incomplete: its members have not been declared yet", agg_name(a));
	while (!is_p("}")) {
		Member *m;
		Val mv;

		if (is_p(".")) {
			char *name;

			advance();
			name = expect_ident();
			m = find_member(a, name);
			if (!m) fail("%s has no member '%s'", agg_name(a), name);
			i = (int)(m - a->mem);
			expect_p("=");
		} else {
			if (i >= a->nmem || (a->isunion && i >= 1)) fail("too many initializers for %s", agg_name(a));
			m = &a->mem[i];
		}
		i++;
		mv = member_val(ap, m, 0);
		if (m->count) init_array_items(mv, m->count, m->name);
		else init_into(mv);
		if (!accept_p(",")) break;
	}
	expect_p("}");
}

void skip_item (void) {
	int depth = 0;

	for (;;) {
		if (cur()->kind == T_EOF) fail("unterminated initializer");
		if (depth == 0 && (is_p(",") || is_p("}"))) return;
		if (is_p("(") || is_p("[") || is_p("{")) depth++;
		else if (is_p(")") || is_p("]") || is_p("}")) depth--;
		advance();
	}
}

void minit_list (Minit *m, int level, long long base, long long len) {
	long long child = 1, pos = 0;
	int i;

	for (i = level + 1; i < m->ndim; i++) child *= m->dim[i];
	while (!is_p("}")) {
		int inner = level == m->ndim - 1;

		if (len >= 0 && pos >= len) fail("too many initializers for '%s'", m->name);
		if (!inner && is_p("{")) {
			if (pos % child) fail("'%s': braces in the middle of a row are not supported", m->name);
			advance();
			minit_list(m, level + 1, base + pos, child);
			pos += child;
		} else if (m->bytes && level == m->ndim - 2 && cur()->kind == T_STR && pos % child == 0) {
			Tok *str = cur();
			unsigned long k;

			if ((long long)str->slen > child) fail("'%s': the string does not fit in a row", m->name);
			advance();
			for (k = 0; !m->dry && k < str->slen; k++) {
				Val e = parse_index(m->flat, lit_int(base + pos + (long long)k));
				Val c = lit_int((unsigned char)str->str[k]);

				c.type = mkt(B_BYTE);
				e.type.tconst = 0;
				store_lvalue(e, c);
			}
			pos += child;
		} else {
			if (!inner && is_aggt(pointee(m->flat.type)))
				fail("'%s': put braces around each row of structs", m->name);
			if (m->dry) skip_item();
			else init_into(parse_index(m->flat, lit_int(base + pos)));
			pos++;
		}
		if (base + pos > m->high) m->high = base + pos;
		if (!accept_p(",")) break;
	}
	expect_p("}");
}

/* "T a[x][y]..." with the first "[x]" already read; first is x, or -1 for "[]" */
void parse_marray (Type et, const char *name, int file, long long first) {
	int unit = type_bytes(et), i, init;
	long long row = 1, total;
	Type pt = pointer_to(et), flat = pt;
	Minit m;
	char *ir;
	Sym *s;

	memset(&m, 0, sizeof m);
	m.name = name;
	m.bytes = unit == 1;
	m.ndim = 1;
	while (accept_p("[")) {
		if (m.ndim >= MAXDIM) fail("array '%s' has too many dimensions", name);
		m.dim[m.ndim] = parse_dim();
		row *= m.dim[m.ndim++];
		if (row > (1 << 28)) fail("array '%s' is too large", name);
		expect_p("]");
	}
	init = accept_p("=");
	if (init && !accept_p("{")) fail("array '%s' needs '{' as its initializer", name);
	if (first < 0) {
		int start = tp;

		if (!init) fail("array '%s' needs its first size or an initializer", name);
		m.dry = 1;
		m.flat = reg_val(flat, "Null");
		minit_list(&m, 0, 0, -1);
		first = (m.high + row - 1) / row;
		if (!first) fail("array '%s' has no size and no elements", name);
		tp = start;
		m.dry = 0;
		m.high = 0;
	}
	if (first > (1 << 28) / row) fail("array '%s' is too large", name);
	m.dim[0] = (int)first;
	total = first * row;

	pt.tconst = 1;
	pt.rank = m.ndim - 1;
	for (i = 0; i < pt.rank; i++) pt.dim[i] = m.dim[i + 1];
	if (file) {
		if (lookup_here(name)) fail("'%s' is already declared", name);
		ir = global_ir(name);
		s = sym_add(name, S_ARR);
		s->ir = ir;
		s->type = pt;
		s->global = 1;
		bprintf(&gdefs, "Define Constant %s %s\n", irtype(pt), ir);
	} else {
		ir = new_local(name, pt, &s, 1);
		bprintf(&F->defs, "\tDefine %s %s\n", irtype(pt), ir);
	}
	s->size = xsprintf("%lld", total);
	emit("Allocate %s %lld Aligned Word -> %s", unit == 1 ? "Bytes" : "Words",
	     unit == 1 ? total : total * (unit / 4), ir);
	if (!init) return;

	{
		Arr a;

		memset(&a, 0, sizeof a);	/* zero everything, then store what is given */
		a.ir = ir;
		a.pt = flat;
		a.unit = unit;
		arr_zero(&a, 0, unit == 1 ? (total + 3) / 4 : total * (unit / 4));
	}
	m.flat = reg_val(flat, ir);
	m.flat.aligned = 1;
	minit_list(&m, 0, 0, total);
}

void parse_array (Type et, const char *name, int file) {
	int unit = type_bytes(et), sized = 0, kind = 0;	/* kind: 1 braces, 2 string */
	long long cnt = 0, size = -1, i;
	Tok *str = NULL;
	Type pt;
	Val n;
	Arr a;
	char *ir, *sz, *asz;
	Sym *s;

	advance();
	if (!is_p("]")) {
		n = implicit(parse_expr(), mkt(B_WORD), "array size");
		sized = 1;
	}
	expect_p("]");

	if (is_p("[")) {
		if (sized && (n.kind != V_LIT || (int32_t)n.lit <= 0))
			fail("multidimensional array '%s' needs positive constant sizes", name);
		parse_marray(et, name, file, sized ? n.lit : -1);
		return;
	}

	if (accept_p("=")) {
		if (is_p("{")) {
			kind = 1;
			advance();
			cnt = count_items();
		} else if (cur()->kind == T_STR) {
			if (!(et.ptr == 0 && et.base == B_BYTE))
				fail("array '%s': only a byte array can be initialized from a string", name);
			kind = 2;
			str = cur();
			cnt = (long long)str->slen + 1;
			advance();
		} else {
			fail("array '%s' needs '{' or a string literal as its initializer", name);
		}
	}

	if (sized && n.kind == V_LIT && (int32_t)n.lit < 0) fail("array '%s' has a negative size", name);
	if (kind) {
		if (sized) {
			if (n.kind != V_LIT) fail("array '%s' has an initializer, so its size must be a constant", name);
			size = n.lit;
			if (kind == 2 && cnt == size + 1) cnt = size;	/* no room for the NUL: C allows that */
			if (cnt > size) {
				if (kind == 2) fail("array '%s' has %lld elements but the string has %lld characters", name, size, (long long)str->slen);
				fail("array '%s' has %lld elements but %lld initializers", name, size, cnt);
			}
		} else {
			if (cnt == 0) fail("array '%s' has no size and no elements", name);
			size = cnt;
		}
		sz = xsprintf("%lld", size);
	} else if (!sized) {
		size = 1;
		sz = xstrdup("1");
	} else if (n.kind == V_LIT) {
		size = n.lit;
		sz = xstrdup(n.op);
	} else if (file) {
		fail("the size of file scope array '%s' must be a constant", name);
	} else if ((n.sym && n.sym->type.tconst) || !n.isvar) {
		sz = xstrdup(n.op);
	} else {
		sz = new_temp(mkt(B_WORD));
		emit("Move %s -> %s", n.op, sz);
	}

	pt = pointer_to(et);
	pt.tconst = 1;
	if (file) {
		if (lookup_here(name)) fail("'%s' is already declared", name);
		ir = global_ir(name);
		s = sym_add(name, S_ARR);
		s->ir = ir;
		s->type = pt;
		s->global = 1;
		bprintf(&gdefs, "Define Constant %s %s\n", irtype(pt), ir);
	} else {
		ir = new_local(name, pt, &s, 1);
		bprintf(&F->defs, "\tDefine %s %s\n", irtype(pt), ir);
	}
	s->size = sz;

	/* a file scope "byte a[] = "text"" can simply point at the text */
	if (file && kind == 2 && cnt == (long long)str->slen + 1) {
		put_string_init(&F->body, str->str, str->slen, ir);
		return;
	}

	asz = sz;
	if ((is_aggt(et) || is_wide(et)) && unit > 4) {
		/* an element is several words long */
		int k, digits = 1;

		for (k = 0; sz[k]; k++) if (!isdigit((unsigned char)sz[k])) digits = 0;
		if (digits) {
			asz = xsprintf("%lld", atoll(sz) * (unit / 4));
		} else {
			asz = new_temp(mkt(B_WORD));
			emit("Multiply %s, %d -> %s", sz, unit / 4, asz);
		}
	}
	emit("Allocate %s %s Aligned Word -> %s", unit == 1 ? "Bytes" : "Words", asz, ir);
	if (!kind) return;

	if (is_aggt(et)) {
		/* every element is a { } list of its own (or another struct to copy) */
		Val av = reg_val(pt, ir);

		if (!file) zero_words(ir, size * (unit / 4));
		for (i = 0; i < cnt; i++) {
			init_into(parse_index(av, lit_int(i)));
			if (i < cnt - 1) { if (!accept_p(",")) fail("expected ',' or '}' in the initializer of '%s'", name); }
			else accept_p(",");
		}
		if (!is_p("}")) fail("expected ',' or '}' in the initializer of '%s'", name);
		advance();
		return;
	}

	memset(&a, 0, sizeof a);
	a.ir = ir;
	a.pt = pt;
	a.unit = unit;
	if (kind == 1) {
		for (i = 0; i < cnt; i++) {
			Val v;

			if (is_p("{")) fail("array '%s': nested initializers are not supported", name);
			v = implicit(parse_expr(), et, "initializer");
			arr_put(&a, i, v, i == cnt - 1);
			if (i < cnt - 1) { if (!accept_p(",")) fail("expected ',' or '}' in the initializer of '%s'", name); }
			else accept_p(",");
		}
		if (!is_p("}")) fail("expected ',' or '}' in the initializer of '%s'", name);
		advance();
	} else {
		for (i = 0; i < cnt; i++) {
			Val v = lit_int(i < (long long)str->slen ? (unsigned char)str->str[i] : 0);

			v.type = mkt(B_BYTE);
			arr_put(&a, i, v, i == cnt - 1);
		}
	}
	/* the rest is zero. File scope memory starts out that way; a local's may be left from before */
	if (!file) {
		long long from = unit == 8 ? cnt * 2 : unit == 4 ? cnt : (cnt + 3) / 4;
		long long to = unit == 8 ? size * 2 : unit == 4 ? size : (size + 3) / 4;

		arr_zero(&a, from, to);
	}
}

void parse_agg_var (Type t, char *name, int file) {
	Type pt = pointer_to(t);
	int words;
	char *ir;
	Sym *s;
	Val dv;

	if (lookup_here(name)) fail("'%s' is already declared%s", name, file ? "" : " in this scope");
	words = type_bytes(t) / 4;		/* fails for an incomplete type */
	if (file) {
		ir = global_ir(name);
		s = sym_add(name, S_VAR);
		s->ir = ir;
		s->type = t;
		s->global = 1;
		bprintf(&gdefs, "Define Constant %s %s\n", irtype(pt), ir);
	} else {
		ir = new_local(name, t, &s, 0);
		bprintf(&F->defs, "\tDefine %s %s\n", irtype(pt), ir);
	}
	emit("Allocate Words %d Aligned Word -> %s", words, ir);
	memset(&dv, 0, sizeof dv);
	dv.kind = V_MEM;
	dv.type = t;
	dv.type.tconst = 0;
	dv.aligned = 1;
	snprintf(dv.op, sizeof dv.op, "%s", ir);
	if (accept_p("=")) {
		if (is_p("{")) {
			advance();
			/* file scope memory starts out as zeros; a local's may be left from before */
			if (!file) zero_words(ir, words);
			init_agg(ir, t);
		} else {
			agg_copy(dv, parse_expr());
		}
	} else if (t.tconst) {
		fail("const variable '%s' needs an initializer", name);
	}
}

int fn_lo, fn_hi;		/* the tokens of the function being compiled */

void parse_boxed_var (Type t, const char *name, int file) {
	Type pt = pointer_to(t);
	char *ir;
	Sym *s;

	if (file) {
		ir = global_ir(name);
		bprintf(&gdefs, "Define Constant %s %s\n", irtype(pt), ir);
	} else {
		ir = unique_ir(name);
		bprintf(&F->defs, "\tDefine %s %s\n", irtype(pt), ir);
	}
	emit("Allocate %s %d Aligned Word -> %s", type_bytes(t) == 1 ? "Bytes" : "Words", type_bytes(t) == 8 ? 2 : 1, ir);
	if (accept_p("=")) {
		Val v = implicit(parse_expr(), t, "initializer");

		emit("%sStore %s Into %s", VOL(t), v.op, ir);
	} else if (t.tconst) {
		fail("const variable '%s' needs an initializer", name);
	}
	s = sym_add(name, S_VAR);
	s->ir = ir;
	s->type = t;
	s->global = file;
	s->boxed = 1;
}

/* the same for a parameter, which arrives in a register: copy it into memory */
void box_param (Sym *s) {
	Type pt = pointer_to(s->type);
	char *bx = unique_ir(xsprintf("%s.box", s->name));

	bprintf(&F->defs, "\tDefine %s %s\n", irtype(pt), bx);
	emit("Allocate %s %d Aligned Word -> %s", type_bytes(s->type) == 1 ? "Bytes" : "Words", type_bytes(s->type) == 8 ? 2 : 1, bx);
	emit("%sStore %s Into %s", VOL(s->type), s->ir, bx);
	s->ir = bx;
	s->boxed = 1;
}

void parse_decl (void) {
	Type base;

	parse_base(&base);
	if (tagged_type && is_p(";")) {	/* "struct t { ... };", "enum { ... };": only declares */
		advance();
		return;
	}
	do {
		Type t = base;
		char *name;

		name = parse_declarator(&t);
		if (is_voidt(t)) fail("variable '%s' cannot be void", name);
		if (is_p("[")) {
			parse_array(t, name, 0);
		} else if (is_aggt(t)) {
			parse_agg_var(t, name, 0);
		} else if (!lookup_here(name) && addr_taken(name, fn_lo, fn_hi)) {
			parse_boxed_var(t, name, 0);
		} else {
			char *ir = unique_ir(name);
			Sym *s;

			if (lookup_here(name)) fail("'%s' is already declared in this scope", name);
			bprintf(&F->defs, "\t%sDefine %s%s %s\n", VOL(t), t.tconst ? "Constant " : "", irtype(t), ir);
			if (accept_p("=")) {
				Sym *f = peek_whole_call(1);

				if (f && same_type(f->rets[0], t)) {
					char *args;

					advance();
					advance();
					args = parse_args(f);
					emit_call(f, args, &ir, 1);
				} else {
					Val v = implicit(parse_expr(), t, "initializer");

					emit("Move %s -> %s", v.op, ir);
				}
			} else if (t.tconst) {
				fail("const variable '%s' needs an initializer", name);
			}
			s = sym_add(name, S_VAR);
			s->ir = ir;
			s->type = t;
		}
	} while (accept_p(","));
	expect_p(";");
}

int tuple_form (void) {
	int close = match_paren(tp), i, depth = 0;

	if (close < 0 || !tok_is_p(&toks[close + 1], ";")) return 0;
	for (i = tp + 1; i < close; i++) {
		if (tok_is_p(&toks[i], "(")) depth++;
		else if (tok_is_p(&toks[i], ")")) depth--;
		else if (depth == 0 && tok_is_p(&toks[i], ",")) return 1;
	}
	return 0;
}

void parse_return (void) {
	char *ops[MAXRET];
	int n = 0, paren = 0;
	Buf b = {0};
	int i;

	advance();
	if (F == &initfn) fail("return outside a function");
	if (is_p("(") && tuple_form()) { advance(); paren = 1; }
	if (!is_p(";") && !(paren && is_p(")"))) {
		do {
			Val v;

			if (n >= F->nrets) fail("too many return values (function returns %d)", F->nrets);
			v = implicit(parse_expr(), F->rets[n], "return value");
			ops[n++] = xstrdup(v.op);
		} while (accept_p(","));
	}
	if (paren) expect_p(")");
	expect_p(";");
	if (n != F->nrets) fail("function returns %d value(s) but this return gives %d", F->nrets, n);
	if (n == 0) { emit("Return (None)"); return; }
	for (i = 0; i < n; i++) bprintf(&b, "%s%s", i ? ", " : "", ops[i]);
	emit("Return (%s)", bstr(&b));
}

void loop_push (char *brk, char *cont) {
	if (F->nloop >= 64) fail("loops nested too deeply");
	F->brk[F->nloop] = brk;
	F->cont[F->nloop++] = cont;
}

Val parse_paren_cond (void) {
	Val c;

	expect_p("(");
	c = rv(parse_full());
	expect_p(")");
	return c;
}

void parse_global_decl (void) {
	Type base, first;
	char *name;
	Sym **keep = NULL;
	int nkeep, i, below, added, nsc = nscopes;

	advance();		/* global */
	parse_base(&base);	/* before the locals are hidden: it may be a typedef made in this function */
	first = base;
	name = parse_declarator(&first);
	if (is_p("(")) fail("'global' declares variables, not functions");

	nkeep = nsyms - scopes[0];
	if (nkeep) {
		keep = xmalloc((unsigned long)nkeep * sizeof *keep);
		memcpy(keep, syms + scopes[0], (unsigned long)nkeep * sizeof *keep);
	}
	nsyms = below = scopes[0];
	nscopes = 0;
	parse_global_var(base, first, name);
	added = nsyms - below;
	nscopes = nsc;
	for (i = 0; i < nkeep; i++) {
		if (nsyms >= symcap) {
			symcap = symcap ? symcap * 2 : 64;
			syms = xrealloc(syms, (unsigned long)symcap * sizeof *syms);
		}
		syms[nsyms++] = keep[i];
	}
	for (i = 0; i < nscopes; i++) scopes[i] += added;
	free(keep);
}

void parse_switch (void) {
	Sw sw;
	Val v;
	char *t;
	int i;

	advance();
	expect_p("(");
	v = mat(parse_full());
	if (val_is_d(v)) fail("switch needs a word or a byte, not a dword");
	v = implicit(v, mkt(B_WORD), "switch expression");
	expect_p(")");
	/* the value is read once, and not from a variable the body might change */
	t = new_temp(mkt(B_WORD));
	emit("Move %s -> %s", v.op, t);

	memset(&sw, 0, sizeof sw);
	sw.up = F->sw;
	sw.dispatch = new_label();
	sw.end = new_label();
	F->sw = &sw;
	emit("Goto %s", sw.dispatch);
	loop_push(sw.end, F->nloop ? F->cont[F->nloop - 1] : NULL);
	parse_stmt();
	F->nloop--;
	emit("Goto %s", sw.end);
	place_label(sw.dispatch);
	for (i = 0; i < sw.n; i++) emit("Goto %s If %s == %lld", sw.lab[i], t, sw.val[i]);
	if (sw.deflt) emit("Goto %s", sw.deflt);
	place_label(sw.end);
	F->sw = sw.up;
}

/* case constant-expression:   and   default:   (the statement after the colon is parsed next) */
void parse_case_label (void) {
	Sw *sw = F->sw;
	char *l;

	if (is_kw("default")) {
		advance();
		if (!sw) fail("'default' outside a switch");
		if (sw->deflt) fail("a switch can have only one 'default'");
		expect_p(":");
		l = new_label();
		sw->deflt = l;
		place_label(l);
	} else {
		long long v;
		int i;

		advance();
		if (!sw) fail("'case' outside a switch");
		v = const_expr();
		expect_p(":");
		if (v < -2147483648LL || v > 4294967295LL) fail("case value %lld does not fit in a word", v);
		/* -1 and 4294967295 are the same word */
		for (i = 0; i < sw->n; i++)
			if ((sw->val[i] & 0xFFFFFFFFLL) == (v & 0xFFFFFFFFLL)) fail("duplicate case value %lld", v);
		if (sw->n >= sw->cap) {
			sw->cap = sw->cap ? sw->cap * 2 : 8;
			sw->val = xrealloc(sw->val, (unsigned long)sw->cap * sizeof *sw->val);
			sw->lab = xrealloc(sw->lab, (unsigned long)sw->cap * sizeof *sw->lab);
		}
		l = new_label();
		sw->val[sw->n] = v;
		sw->lab[sw->n++] = l;
		place_label(l);
	}
}

/* The label with this name in the current function, made when it is first seen */
Lab *find_label (const char *name) {
	int i;

	for (i = 0; i < F->nlab; i++) if (strcmp(F->lab[i].name, name) == 0) return &F->lab[i];
	if (F->nlab == F->caplab) {
		F->caplab = F->caplab ? F->caplab * 2 : 8;
		F->lab = xrealloc(F->lab, (unsigned long)F->caplab * sizeof *F->lab);
	}
	memset(&F->lab[F->nlab], 0, sizeof F->lab[0]);
	F->lab[F->nlab].name = xstrdup(name);
	F->lab[F->nlab].ir = new_label();
	F->lab[F->nlab].line = cur_line;
	return &F->lab[F->nlab++];
}

/* Every label that was jumped to must have been written somewhere in the function */
void check_labels (void) {
	int i;

	for (i = 0; i < F->nlab; i++)
		if (!F->lab[i].defined) {
			cur_line = F->lab[i].line;
			fail("label '%s' is used but never defined in '%s'", F->lab[i].name, F->name);
		}
}

void parse_comma_stmts (void) {
	do parse_simple_stmt(); while (accept_p(","));
}

void parse_stmt (void) {
	if (is_kw("global")) { parse_global_decl(); return; }
	if (is_p("{")) {
		advance();
		scope_push();
		while (!is_p("}")) {
			if (cur()->kind == T_EOF) fail("unexpected end of file in block");
			parse_stmt();
		}
		advance();
		scope_pop();
		return;
	}
	if (accept_p(";")) return;
	if (cur()->kind == T_IDENT && !is_reserved(cur()->text) && tok_is_p(peekn(1), ":")) {
		Lab *l = find_label(cur()->text);

		if (l->defined) fail("label '%s' is defined twice", l->name);
		l->defined = 1;
		advance();
		advance();
		place_label(l->ir);
		/* the statement the label belongs to; a label may also end a block */
		if (!is_p("}")) parse_stmt();
		return;
	}
	if (is_kw("goto")) {
		Lab *l;

		advance();
		l = find_label(expect_ident());
		expect_p(";");
		emit("Goto %s", l->ir);
		return;
	}
	if (is_kw("if")) {
		char *lelse = new_label();

		advance();
		branch(parse_paren_cond(), 0, lelse);
		parse_stmt();
		if (is_kw("else")) {
			char *lend = new_label();

			advance();
			emit("Goto %s", lend);
			place_label(lelse);
			parse_stmt();
			place_label(lend);
		} else {
			place_label(lelse);
		}
		return;
	}
	if (is_kw("while")) {
		char *lcond = new_label(), *lend = new_label();

		advance();
		place_label(lcond);
		branch(parse_paren_cond(), 0, lend);
		loop_push(lend, lcond);
		parse_stmt();
		F->nloop--;
		emit("Goto %s", lcond);
		place_label(lend);
		return;
	}
	if (is_kw("do")) {
		char *ltop = new_label(), *lcont = new_label(), *lend = new_label();

		advance();
		place_label(ltop);
		loop_push(lend, lcont);
		parse_stmt();
		F->nloop--;
		if (!is_kw("while")) fail("expected 'while' after do body");
		advance();
		place_label(lcont);
		branch(parse_paren_cond(), 1, ltop);
		expect_p(";");
		place_label(lend);
		return;
	}
	if (is_kw("for")) {
		char *lcond = new_label(), *lcont = new_label(), *lend = new_label();
		int step_pos, depth = 0, after;

		advance();
		expect_p("(");
		scope_push();
		if (!is_p(";")) {
			if (tok_starts_type(cur())) parse_decl();
			else { parse_comma_stmts(); expect_p(";"); }
		} else {
			advance();
		}
		place_label(lcond);
		if (!is_p(";")) branch(rv(parse_full()), 0, lend);
		expect_p(";");
		step_pos = tp;
		for (;;) {
			if (cur()->kind == T_EOF) fail("unterminated for");
			if (is_p("(")) depth++;
			else if (is_p(")")) { if (depth == 0) break; depth--; }
			advance();
		}
		advance();
		loop_push(lend, lcont);
		parse_stmt();
		F->nloop--;
		after = tp;
		place_label(lcont);
		tp = step_pos;
		cur_line = toks[tp].line;
		if (!is_p(")")) parse_comma_stmts();
		tp = after;
		cur_line = toks[tp].line;
		emit("Goto %s", lcond);
		place_label(lend);
		scope_pop();
		return;
	}
	if (is_kw("switch")) { parse_switch(); return; }
	if (is_kw("case") || is_kw("default")) { parse_case_label(); return; }
	if (is_kw("break") || is_kw("continue")) {
		int brk = is_kw("break");

		advance();
		expect_p(";");
		if (F->nloop == 0) fail("%s outside a loop%s", brk ? "break" : "continue", brk ? " or switch" : "");
		/* a switch is left by break, but continue belongs to the loop around it */
		if (!brk && !F->cont[F->nloop - 1]) fail("continue outside a loop");
		emit("Goto %s", brk ? F->brk[F->nloop - 1] : F->cont[F->nloop - 1]);
		return;
	}
	if (is_kw("return")) { parse_return(); return; }
	if (is_kw("typedef")) { parse_typedef(); return; }
	if (tok_starts_type(cur())) { parse_decl(); return; }
	parse_comma_stmts();
	expect_p(";");
}

int same_sig (Sym *f, Type *rets, int nrets, Type *params, int nparams, int variadic) {
	int i;

	if (f->nrets != nrets || f->nparams != nparams || f->variadic != variadic) return 0;
	for (i = 0; i < nrets; i++) if (!same_type(f->rets[i], rets[i])) return 0;
	for (i = 0; i < nparams; i++) if (!same_type(f->params[i], params[i])) return 0;
	return 1;
}

char *type_list (Type *v, int n) {
	Buf b = {0};
	int i;

	if (n == 0) return xstrdup("None");
	for (i = 0; i < n; i++) bprintf(&b, "%s%s", i ? ", " : "", irtype(v[i]));
	return xstrdup(bstr(&b));
}

/* a function's parameter types as the IR writes them, ending in "..." if it takes more */
char *param_list (Sym *f) {
	char *l = type_list(f->params, f->nparams);

	if (!f->variadic) return l;
	return f->nparams ? xsprintf("%s, ...", l) : xstrdup("...");
}

void parse_function (Type *rets, int nrets, char *name) {
	Type params[MAXPARAM];
	char *pnames[MAXPARAM];
	int nparams = 0, i, variadic = 0;
	Sym *f;

	expect_p("(");
	for (i = void_param_words(); i > 0; i--) advance();
	if (!is_p(")")) {
		do {
			if (accept_p("...")) { variadic = 1; break; }
			if (nparams >= MAXPARAM) fail("too many parameters");
			params[nparams] = parse_type_name(&pnames[nparams]);
			if (is_voidt(params[nparams])) fail("parameter cannot be void");
			if (!pnames[nparams] && cur()->kind == T_IDENT && !is_reserved(cur()->text)) pnames[nparams] = expect_ident();
			if (is_p("[")) params[nparams] = parse_array_param(params[nparams]);
			if (is_aggt(params[nparams]))
				fail("parameter %d of '%s' is a %s; pass a pointer to it instead", nparams + 1, name, agg_name(params[nparams].agg));
			nparams++;
		} while (accept_p(","));
	}
	expect_p(")");

	f = lookup(name);
	if (f) {
		if (f->kind != S_FUNC) fail("'%s' is already declared as %s", name, f->kind == S_TYPE ? "a type" : "a variable");
		if (!same_sig(f, rets, nrets, params, nparams, variadic)) fail("conflicting declaration of '%s'", name);
	} else {
		f = sym_add(name, S_FUNC);
		f->ir = f->name;
		f->global = 1;
		f->nrets = nrets;
		f->nparams = nparams;
		f->variadic = variadic;
		for (i = 0; i < nrets; i++) f->rets[i] = rets[i];
		for (i = 0; i < nparams; i++) f->params[i] = params[i];
		use_name(f->ir);
		nglobal_used = nused;
	}
	if (accept_p(";")) return;
	if (!is_p("{")) fail("expected ';' or a function body");
	if (f->defined) fail("function '%s' is defined twice", name);
	f->defined = 1;

	{
		Fn fn;
		Buf head = {0};

		fn_lo = tp;
		fn_hi = match_brace(tp);

		memset(&fn, 0, sizeof fn);
		F = &fn;
		fn.name = name;
		fn.nrets = nrets;
		fn.variadic = variadic;
		for (i = 0; i < nrets; i++) fn.rets[i] = rets[i];
		nused = nglobal_used;
		scope_push();
		bprintf(&head, "Function (%s) %s (", type_list(rets, nrets), name);
		if (nparams == 0 && !variadic) bputs(&head, "None");
		for (i = 0; i < nparams; i++) {
			char *ir;
			Sym *s;

			if (!pnames[i]) fail("parameter %d of '%s' needs a name", i + 1, name);
			ir = new_local(pnames[i], params[i], &s, 0);
			bprintf(&head, "%s%s %s", i ? ", " : "", irtype(params[i]), ir);
		}
		if (variadic) bprintf(&head, "%s...", nparams ? ", " : "");
		bputs(&head, ")\n");
		for (i = 0; i < nparams; i++) {
			Sym *ps = lookup(pnames[i]);

			if (ps && (ps->type.tvol || addr_taken(pnames[i], fn_lo, fn_hi))) box_param(ps);
		}

		advance();		/* the { */
		while (!is_p("}")) {
			if (cur()->kind == T_EOF) fail("unexpected end of file in function '%s'", name);
			parse_stmt();
		}
		advance();
		check_labels();
		if (nrets == 0) emit("Return (None)");
		scope_pop();

		bputs(&funcs, bstr(&head));
		bputs(&funcs, bstr(&fn.defs));
		bputs(&funcs, bstr(&fn.body));
		bprintf(&funcs, "Finish Function %s\n\n", name);
		F = NULL;
		nused = nglobal_used;
	}
}

void parse_global_var (Type base, Type first, char *name) {
	Type t = first;
	Fn *saved = F;

	F = &initfn;		/* initializers run once, before main, in the Initialize block */
	for (;;) {
		Sym *s;

		if (lookup_here(name)) fail("'%s' is already declared", name);
		if (is_voidt(t)) fail("variable '%s' cannot be void", name);

		if (is_p("[")) {
			parse_array(t, name, 1);
		} else if (is_aggt(t)) {
			parse_agg_var(t, name, 1);
		} else if (addr_taken(name, 0, ntoks)) {
			parse_boxed_var(t, name, 1);
		} else if (accept_p("=")) {
			Sym *f;
			char *ir = global_ir(name);

			if (t.tconst)
				bprintf(&gdefs, "%sDefine Constant %s %s\n", VOL(t), irtype(t), ir);
			else
				bprintf(&gdefs, "%sDefine %s %s\n", VOL(t), irtype(t), ir);

			f = peek_whole_call(1);
			if (f && same_type(f->rets[0], t)) {
				char *args, *dest = ir;

				advance();
				advance();
				args = parse_args(f);
				emit_call(f, args, &dest, 1);
			} else {
				Val v = implicit(parse_expr(), t, "initializer");

				emit("Move %s -> %s", v.op, ir);
			}

			s = sym_add(name, S_VAR);
			s->ir = ir;
			s->type = t;
			s->global = 1;
		} else {
			char *ir = global_ir(name);

			s = sym_add(name, S_VAR);
			s->ir = ir;
			s->type = t;
			s->global = 1;
			s->external = 0;
			bprintf(&gdefs, "%sDefine %s %s\n", VOL(t), irtype(t), ir);
		}

		if (!accept_p(",")) break;
		t = base;
		name = parse_declarator(&t);
	}
	F = saved;
	expect_p(";");
}

void parse_top (void) {
	while (cur()->kind != T_EOF) {
		Type base, first, rets[MAXRET];
		int nrets = 1;
		char *name;

		if (is_kw("typedef")) { parse_typedef(); continue; }
		accept_kw("global");		/* redundant out here; it is for use inside functions */
		parse_base(&base);
		if (tagged_type && is_p(";")) {	/* "struct t { ... };", "enum { ... };": only declares */
			advance();
			continue;
		}
		first = base;
		parse_stars(&first);
		if (is_p("(") && tok_is_p(peekn(1), "*")) {	/* word (*name)(word) ... : a global function pointer */
			parse_fnptr_decl(&first, &name, 1);
			if (!name) fail("expected an identifier");
			parse_global_var(base, first, name);
			continue;
		}
		rets[0] = first;
		if (is_p(",") && tok_starts_type(peekn(1))) {
			while (accept_p(",")) {
				if (nrets >= MAXRET) fail("too many return values");
				rets[nrets++] = parse_type_full();
			}
		}
		name = expect_ident();
		if (is_p("(")) {
			int i;

			for (i = 0; i < nrets; i++)
				if (is_aggt(rets[i]))
					fail("'%s' returns a %s; return a pointer to it instead", name, agg_name(rets[i].agg));
			for (i = 0; i < nrets; i++)
				if (is_voidt(rets[i])) {
					if (nrets > 1) fail("void cannot appear in a result list");
					nrets = 0;
				}
			parse_function(rets, nrets, name);
		} else {
			if (nrets > 1) fail("expected a function after a result list");
			parse_global_var(base, first, name);
		}
	}
}

int main (int argc, char **argv) {
	char *src;
	int i, any = 0;
	Sym *mainf;

	for (i = 1; i < argc; i++) {
		if (!strcmp(argv[i], "-flenient-convert")) lenient_convert = 1;
		else if (!strcmp(argv[i], "-fno-lenient-convert")) lenient_convert = extra_lenient_convert = 0;
		else if (!strcmp(argv[i], "-fextra-lenient-convert")) lenient_convert = extra_lenient_convert = 1;
		else if (!strcmp(argv[i], "-fno-extra-lenient-convert")) extra_lenient_convert = 0;
		else {
			fprintf(stderr, "usage: %s [-flenient-convert] [-fextra-lenient-convert] < file.c > file.ir\n", argv[0]);
			return 1;
		}
	}

	src = read_all(stdin);
	toks = lex(src, &ntoks);
	tp = 0;
	cur_line = toks[0].line;
	parse_top();

	/* external functions and variables */
	for (i = 0; i < nsyms; i++) {
		Sym *s = syms[i];

		if (s->kind == S_FUNC && !s->defined) {
			printf("External Function (%s) %s (%s)\n", type_list(s->rets, s->nrets), s->name, param_list(s));
			any = 1;
		} else if (s->external) {
			printf("%sExternal %s%s %s\n", VOL(s->type), s->type.tconst ? "Constant " : "", irtype(s->type), s->name);
			any = 1;
		}
	}
	if (any) printf("\n");
	if (gdefs.len) printf("%s\n", bstr(&gdefs));
	if (initfn.body.len || initfn.defs.len)
		printf("Initialize\n%s%sFinish Initialize\n\n", bstr(&initfn.defs), bstr(&initfn.body));
	mainf = lookup("main");
	if (mainf && mainf->kind == S_FUNC && mainf->defined) printf("Entry main\n\n");
	printf("%s", bstr(&funcs));
	return 0;
}

