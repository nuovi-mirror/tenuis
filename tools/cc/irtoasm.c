#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "helper.h"
#include "irtoasm.h"

static int is_vol (const char *name) {
	int i;

	for (i = 0; i < nvnames; i++)
		if (!strcmp(vnames[i], name)) return 1;
	return 0;
}

static void strip_volatile (void) {
	int i;

	lvol = xmalloc((unsigned long)nlines);
	memset(lvol, 0, (unsigned long)nlines);
	for (i = 0; i < nlines; i++) {
		char *s = lines[i] + strspn(lines[i], " \t"), *end, *name;

		if (strncmp(s, "Volatile ", 9)) continue;
		lvol[i] = 1;
		memset(s, ' ', 9);
		s += 9;
		if (strncmp(s, "Define ", 7) && strncmp(s, "External ", 9)) continue;
		for (end = s + strlen(s); end > s && isspace((unsigned char)end[-1]); end--) ;
		for (name = end; name > s && !isspace((unsigned char)name[-1]); name--) ;
		vnames = xrealloc(vnames, (unsigned long)(nvnames + 1) * sizeof *vnames);
		vnames[nvnames] = xmalloc((unsigned long)(end - name) + 1);
		memcpy(vnames[nvnames], name, (unsigned long)(end - name));
		vnames[nvnames++][end - name] = 0;
	}
}

/* text in */
void read_input (void) {
	Buf b = {0};
	char chunk[4096];
	unsigned long n;
	char *p, *e;
	int cap = 0;

	while ((n = fread(chunk, 1, sizeof chunk, stdin)) > 0) putn(&b, chunk, n);
	p = bstr(&b);
	for (;;) {
		e = strchr(p, '\n');
		if (e) *e = 0;
		if (nlines == cap) {
			cap = cap ? cap * 2 : 256;
			lines = xrealloc(lines, (unsigned long)cap * sizeof *lines);
		}
		lines[nlines++] = p;
		if (!e) break;
		p = e + 1;
	}
	strip_volatile();
}

void tfree (Toks *t) {
	int i;

	for (i = 0; i < t->n; i++) free(t->v[i]);
	t->n = 0;
}

void tadd (Toks *t, const char *s, unsigned long n) {
	char *d;

	if (t->n == t->cap) {
		t->cap = t->cap ? t->cap * 2 : 16;
		t->v = xrealloc(t->v, (unsigned long)t->cap * sizeof *t->v);
	}
	d = xmalloc(n + 1);
	memcpy(d, s, n);
	d[n] = 0;
	t->v[t->n++] = d;
}

/* words, ( ) , and "strings" (kept whole, quotes and escapes included) */
void tokenize (const char *s, Toks *t) {
	const char *b;

	tfree(t);
	while (*s) {
		if (isspace((unsigned char)*s)) { s++; continue; }
		if (*s == '(' || *s == ')' || *s == ',') { tadd(t, s, 1); s++; continue; }
		b = s;
		if (*s == '"') {
			s++;
			while (*s && *s != '"') s += (*s == '\\' && s[1]) ? 2 : 1;
			if (*s != '"') fail("unterminated string");
			s++;
		} else {
			while (*s && !isspace((unsigned char)*s) && *s != '(' && *s != ')' && *s != ',') s++;
		}
		tadd(t, b, (unsigned long)(s - b));
	}
}

const char *tk (Toks *t, int i) {
	return i >= 0 && i < t->n ? t->v[i] : "";
}

void want (Toks *t, int i, const char *s) {
	if (strcmp(tk(t, i), s)) fail("malformed '%s' instruction (expected '%s')", tk(t, 0), s);
}

void need_n (Toks *t, int n) {
	if (t->n != n) fail("malformed '%s' instruction", tk(t, 0));
}

int is_number (const char *s) {
	if (*s == '-') s++;
	if (!*s) return 0;
	for (; *s; s++) if (!isdigit((unsigned char)*s)) return 0;
	return 1;
}

/* text out */
static int names_volatile (const char *s) {
	int i;

	while (*s) {
		size_t n = strcspn(s, " ,\t");

		for (i = 0; n && i < nvlabels; i++)
			if (strlen(vlabels[i]) == n && !memcmp(vlabels[i], s, n)) return 1;
		s += n ? n : 1;
	}
	return 0;
}

void ins (const char *fmt, ...) {
	char buf[256];
	va_list ap;
	const char *p;
	int ops = 0;

	va_start(ap, fmt);
	vsnprintf(buf, sizeof buf, fmt, ap);
	va_end(ap);
	p = strchr(buf, ' ');
	if (p) for (ops = 1; *p; p++) if (*p == ',') ops++;
	ncode += 1 + (unsigned long)ops;	/* the opcode and its operands */
	bprintf(&code, "\t%s%s\n", vline || names_volatile(buf) ? "volatile " : "", buf);
}

void label (const char *l) {
	bprintf(&code, "%s:\n", l);
}

void comment (const char *ir) {
	while (*ir == ' ' || *ir == '\t') ir++;
	bprintf(&code, "\t; %.150s\n", ir);
}

/* a label that has not been used yet, made from a and b */
char *mklabel (const char *a, const char *b) {
	char base[40], out[64];
	unsigned k = 0;
	int i;

	snprintf(base, sizeof base, "%s_%s", a, b);
	for (i = 0; base[i]; i++)
		if (!isalnum((unsigned char)base[i]) && base[i] != '_') base[i] = '_';
	snprintf(out, sizeof out, "%s", base);
	for (;;) {
		for (i = 0; i < nused; i++) if (!strcmp(used[i], out)) break;
		if (i == nused) break;
		snprintf(out, sizeof out, "%s_%u", base, ++k);
	}
	if (nused == cused) {
		cused = cused ? cused * 2 : 256;
		used = xrealloc(used, (unsigned long)cused * sizeof *used);
	}
	return used[nused++] = xstrdup(out);
}

/* symbols */

/* a type may start with Signed or Unsigned: 0 for neither, 1 for Signed, 2 for Unsigned */
int sign_of (Toks *t, int from) {
	const char *a = tk(t, from);

	return !strcmp(a, "Signed") ? 1 : !strcmp(a, "Unsigned") ? 2 : 0;
}

int is_unsigned (Toks *t, int from) {
	return sign_of(t, from) == 2;
}

int base_type (Toks *t, int from, int to) {
	const char *a = tk(t, from), *b = tk(t, from + 1);

	if (to - from == 1) {
		if (!strcmp(a, "Word")) return T_WORD;
		if (!strcmp(a, "Byte")) return T_BYTE;
		if (!strcmp(a, "Boolean")) return T_BOOL;
		if (!strcmp(a, "DWord")) return T_DWORD;
		if (!strcmp(a, "Double")) return T_DOUBLE;
	} else if (to - from == 2 && !strcmp(b, "Pointer")) {
		if (!strcmp(a, "Byte")) return T_BPTR;
		if (!strcmp(a, "Word")) return T_WPTR;
		if (!strcmp(a, "DWord")) return T_DPTR;
	}
	fail("unknown type '%s'", a);
}

int classify (Toks *t, int from, int to) {
	int sign = sign_of(t, from), type;

	if (sign) {
		if (to - from < 2) fail("'%s' needs a type after it", tk(t, from));
		from++;
	}
	type = base_type(t, from, to);
	if (sign && (type == T_BOOL || type == T_DOUBLE))
		fail("%s does not apply to a %s", tk(t, from - 1), tk(t, from));
	if (sign == 1 && type == T_BYTE)
		fail("Signed Byte is not supported (a Byte is zero extended)");
	return type;
}

/* how many words a value of this type takes on the stack and in memory */
int is64 (int type) {
	return type == T_DWORD || type == T_DOUBLE;
}

int words_of (int type) {
	return is64(type) ? 2 : 1;
}

/* a pointer to words (not bytes) */
int waddr (int type) {
	return type == T_WPTR || type == T_DPTR;
}

int type_list (Toks *t, int from, int to, int *out, int *variadic) {
	int n = 0, s = from, i;

	if (to <= from || (to - from == 1 && !strcmp(tk(t, from), "None"))) return 0;
	for (i = from; i <= to; i++) {
		if (i < to && strcmp(t->v[i], ",")) continue;
		if (variadic && i - s == 1 && !strcmp(t->v[s], "...")) {
			*variadic = 1;
		} else {
			if (i == s) fail("malformed type list");
			out[n++] = classify(t, s, i);
		}
		s = i + 1;
	}
	return n;
}

Sym *sym_find (SymTab *tab, const char *name) {
	int i;

	for (i = 0; i < tab->n; i++)
		if (!strcmp(tab->v[i]->name, name)) return tab->v[i];
	return NULL;
}

/* which of f's locals is called name (-1: none) */
int fn_local (Fn *f, const char *name) {
	int i;

	for (i = 0; i < f->nl; i++)
		if (!strcmp(f->lname[i], name)) return i;
	return -1;
}

/* a new variable: a register (a d register for a DWord or a Double), or zeroed memory: a word, or two for those */
Sym *sym_add (SymTab *tab, const char *prefix, const char *name, int type, int uns) {
	Sym *s;

	if (sym_find(tab, name)) fail("'%s' is defined twice", name);
	s = xmalloc(sizeof *s);
	s->name = xstrdup(name);
	s->label = mklabel(prefix, name);
	if (is_vol(name)) {
		vlabels = xrealloc(vlabels, (unsigned long)(nvlabels + 1) * sizeof *vlabels);
		vlabels[nvlabels++] = s->label;
	}
	s->type = type;
	s->uns = uns;
	s->reg = -1;
	s->used = 1;
	if (tab == &ltab && cur && cur->planned) {
		int k = fn_local(cur, name);

		if (k >= 0) {
			s->reg = is_vol(name) ? -1 : cur->lreg[k];
			s->used = cur->lw[k] > 0;
		}
	}
	if (tab->n == tab->cap) {
		tab->cap = tab->cap ? tab->cap * 2 : 64;
		tab->v = xrealloc(tab->v, (unsigned long)tab->cap * sizeof *tab->v);
	}
	tab->v[tab->n++] = s;
	if (s->reg < 0) {
		if (is64(type)) {		/* high word first */
			bprintf(&data, "%s: .word x2 0\n", s->label);
			ndata += 2;
		} else {
			bprintf(&data, "%s: .word 0\n", s->label);
			ndata++;
		}
	}
	return s;
}

Sym *lookup (const char *name) {
	Sym *s = sym_find(&ltab, name);

	return s ? s : sym_find(&gtab, name);
}

Sym *dst (const char *name) {
	Sym *s = lookup(name);

	if (!s) fail("unknown variable '%s'", name);
	return s;
}

/* a decimal constant as a 64-bit pattern: -2^63 .. 2^64 - 1 */
int parse_d (const char *s, unsigned long long *out, int *neg) {
	unsigned long long v = 0;
	const char *p = s;

	*neg = *p == '-';
	if (*neg) p++;
	if (!*p) return 0;
	for (; *p; p++) {
		unsigned long long dg;

		if (*p < '0' || *p > '9') return 0;
		dg = (unsigned long long)(*p - '0');
		if (v > (~0ULL - dg) / 10) return 0;
		v = v * 10 + dg;
	}
	if (*neg) {
		if (v > 0x8000000000000000ULL) return 0;
		v = 0 - v;
	}
	*out = v;
	return 1;
}

int fbits (const char *s, unsigned long long *out) {
	unsigned long long v = 0;
	int n = 0;

	if (s[0] != '0' || (s[1] != 'x' && s[1] != 'X')) return 0;
	for (s += 2; *s; s++, n++) {
		int dg = hexval(*s);

		if (dg < 0 || n == 16) return 0;
		v = v << 4 | (unsigned long long)dg;
	}
	if (!n) return 0;
	*out = v;
	return 1;
}

const char *tname (int type) {
	return type == T_DOUBLE ? "a Double" : "a DWord";
}

Opnd mkopnd (const char *tok, int mode) {
	Opnd o = {0};
	Sym *s = lookup(tok);

	if (s) {
		if (mode == M_WORD && is64(s->type))
			fail("'%s' is %s and does not fit in a word (use Convert)", tok, tname(s->type));
		if (mode == M_DWORD && s->type != T_DWORD)
			fail("'%s' is not a DWord (use Convert)", tok);
		if (mode == M_DOUBLE && s->type != T_DOUBLE)
			fail("'%s' is not a Double (use Convert)", tok);
		if (mode == M_64 && !is64(s->type))
			fail("'%s' is not a DWord or a Double (use Convert)", tok);
		o.sym = s;
		o.isd = is64(s->type);
		o.isf = s->type == T_DOUBLE;
		return o;
	}
	o.lit = 1;
	if (fbits(tok, &o.dv)) {
		if (mode == M_WORD || mode == M_DWORD)
			fail("the Double constant %s where %s is needed (use Convert)", tok, mode == M_WORD ? "a word" : "a DWord");
		o.isd = o.isf = 1;
		o.text = tok;
		return o;
	}
	if (mode == M_DOUBLE) fail("'%s' is not a Double variable or a Double constant (0x and its 64 bits)", tok);
	if (is_number(tok)) {
		if (mode == M_WORD) {
			long long v = strtoll(tok, NULL, 10);

			if (v < -2147483648LL || v > 4294967295LL) fail("constant %s does not fit in a word", tok);
		} else {
			int neg;

			if (!parse_d(tok, &o.dv, &neg)) fail("constant %s does not fit in 64 bits", tok);
			o.wide = neg ? o.dv < 0xFFFFFFFF80000000ULL : o.dv > 0xFFFFFFFFULL;
			o.isd = mode == M_DWORD || mode == M_64;
		}
		o.text = tok;
	}
	else if (mode == M_DWORD || mode == M_64) fail("'%s' is not a DWord or Double variable or a constant", tok);
	else if (!strcmp(tok, "True")) o.text = "1";
	else if (!strcmp(tok, "False") || !strcmp(tok, "Null")) o.text = "0";
	else fail("unknown name '%s'", tok);
	return o;
}

Opnd opnd (const char *tok) { return mkopnd(tok, M_WORD); }
Opnd dopnd (const char *tok) { return mkopnd(tok, M_DWORD); }
Opnd fopnd (const char *tok) { return mkopnd(tok, M_DOUBLE); }
Opnd aopnd (const char *tok) { return mkopnd(tok, M_ANY); }
Opnd wopnd (const char *tok) { return mkopnd(tok, M_64); }

/* an operand of a 64-bit type: a DWord or a Double, whichever the type says */
Opnd topnd (const char *tok, int type) {
	return type == T_DOUBLE ? fopnd(tok) : dopnd(tok);
}

int is_dsym (const char *tok) {
	Sym *s = lookup(tok);

	return s && s->type == T_DWORD;
}

/* a Double variable or a Double constant: a comparison of those is a floating one */
int is_fsym (const char *tok) {
	Sym *s = lookup(tok);
	unsigned long long dv;

	if (s) return s->type == T_DOUBLE;
	return fbits(tok, &dv);
}

/* functions and the call graph */

Fn *fn_find (const char *name) {
	int i;

	for (i = 0; i < nfns; i++)
		if (!strcmp(fns[i]->name, name)) return fns[i];
	return NULL;
}

Fn *fn_get (const char *name) {
	Fn *f = fn_find(name);

	if (f) return f;
	f = xmalloc(sizeof *f);
	memset(f, 0, sizeof *f);
	f->name = xstrdup(name);
	f->label = mklabel("f", name);
	f->id = nfns;
	fns = xrealloc(fns, (unsigned long)(nfns + 1) * sizeof *fns);
	fns[nfns++] = f;
	return f;
}

void add_call (Fn *from, Fn *to) {
	if (from->ncalls == from->ccalls) {
		from->ccalls = from->ccalls ? from->ccalls * 2 : 8;
		from->calls = xrealloc(from->calls, (unsigned long)from->ccalls * sizeof *from->calls);
	}
	from->calls[from->ncalls++] = to;
}

int walk (Fn *a, Fn *b, char *seen) {
	int i;

	if (a == b) return 1;
	if (seen[a->id]) return 0;
	seen[a->id] = 1;
	for (i = 0; i < a->ncalls; i++)
		if (walk(a->calls[i], b, seen)) return 1;
	return 0;
}

/* can a call to a end up running b? */
int reach (Fn *a, Fn *b) {
	char *seen = xmalloc((unsigned long)nfns);
	int r;

	memset(seen, 0, (unsigned long)nfns);
	r = walk(a, b, seen);
	free(seen);
	return r;
}

/* Function (types) name (types names [, ...]) */
void parse_hdr (Toks *t, Hdr *h) {
	int i, j, s;

	want(t, 1, "(");
	for (j = 2; j < t->n && strcmp(t->v[j], ")"); j++) ;
	if (j + 2 >= t->n) fail("malformed Function line");
	h->rtype = xmalloc((unsigned long)t->n * sizeof *h->rtype);
	h->nrets = type_list(t, 2, j, h->rtype, NULL);
	h->nrw = 0;
	for (i = 0; i < h->nrets; i++) h->nrw += words_of(h->rtype[i]);
	h->name = t->v[j + 1];
	want(t, j + 2, "(");
	want(t, t->n - 1, ")");
	h->nparams = 0;
	h->npw = 0;
	h->variadic = 0;
	h->ptype = xmalloc((unsigned long)t->n * sizeof *h->ptype);
	h->puns = xmalloc((unsigned long)t->n * sizeof *h->puns);
	h->pname = xmalloc((unsigned long)t->n * sizeof *h->pname);
	i = j + 3;
	if (i == t->n - 1 || (i + 1 == t->n - 1 && !strcmp(t->v[i], "None"))) return;
	for (s = i; i < t->n; i++) {
		if (i == t->n - 1 || !strcmp(t->v[i], ",")) {
			if (i - s == 1 && !strcmp(t->v[s], "...")) {
				if (i != t->n - 1) fail("'...' must be the last parameter");
				h->variadic = 1;
				break;
			}
			if (i - s < 2) fail("malformed parameter");
			h->ptype[h->nparams] = classify(t, s, i - 1);
			h->puns[h->nparams] = is_unsigned(t, s);
			h->npw += words_of(h->ptype[h->nparams]);
			h->pname[h->nparams] = t->v[i - 1];
			h->nparams++;
			s = i + 1;
		}
	}
}

int in_list (char **v, int n, const char *name) {
	int i;

	for (i = 0; i < n; i++)
		if (!strcmp(v[i], name)) return 1;
	return 0;
}

int is_garray (const char *name) {
	return in_list(gconst, ngconst, name) && in_list(garr, ngarr, name);
}

void prescan (void) {
	Toks t = {0};
	Fn *f = NULL, *c;
	Hdr h;
	int i, j, inbody = 0;

	for (i = 0; i < nlines; i++) {
		const char *op;

		cur_line = (unsigned)i + 1;
		tokenize(lines[i], &t);
		if (t.n == 0) continue;
		op = t.v[0];
		if (!strcmp(op, "Function") || !strcmp(op, "Initialize")) inbody = 1;
		else if (!strcmp(op, "Finish")) inbody = 0;
		if (!inbody && !lvol[i] && t.n > 3 && !strcmp(op, "Define") && !strcmp(t.v[1], "Constant")) {
			gconst = xrealloc(gconst, (unsigned long)(ngconst + 1) * sizeof *gconst);
			gconst[ngconst++] = xstrdup(t.v[t.n - 1]);
		}
		if (f && !strcmp(f->name, ".init") && t.n == 7 && !strcmp(op, "Allocate")) {
			garr = xrealloc(garr, (unsigned long)(ngarr + 1) * sizeof *garr);
			garr[ngarr++] = xstrdup(t.v[6]);
		}
		if (!strcmp(op, "Function")) {
			parse_hdr(&t, &h);
			f = fn_get(h.name);
			if (f->defined) fail("function '%s' is defined twice", h.name);
			f->defined = 1;
			f->external = 0;
			f->nrets = h.nrw;
			f->have_sig = 1;
			f->nptypes = h.nparams;
			f->ptype = h.ptype;
			f->nrtypes = h.nrets;
			f->rtype = h.rtype;
			f->hasbody = 1;
			f->first = i;
		} else if (!strcmp(op, "External") && !strcmp(tk(&t, 1), "Function")) {
			Toks ext = t;
			ext.v++;
			ext.n--;
			want(&ext, 1, "(");
			for (j = 2; j < ext.n && strcmp(ext.v[j], ")"); j++) ;
			if (j + 2 >= ext.n) fail("malformed External Function line");
			h.name = ext.v[j + 1];
			f = fn_get(h.name);
			if (!f->defined) {
				int *rt = xmalloc((unsigned long)ext.n * sizeof *rt);
				int *pt = xmalloc((unsigned long)ext.n * sizeof *pt);
				int k, var = 0, words = 0;

				h.nrets = type_list(&ext, 2, j, rt, NULL);
				for (k = 0; k < h.nrets; k++) words += words_of(rt[k]);
				f->external = 1;
				f->nrets = words;
				f->have_sig = 1;
				f->nrtypes = h.nrets;
				f->rtype = rt;
				f->nptypes = type_list(&ext, j + 3, ext.n - 1, pt, &var);
				f->ptype = pt;
			}
		} else if (!strcmp(op, "Initialize")) {
			f = fn_get(".init");
			f->defined = 1;
			f->hasbody = 1;
			f->first = i;
		} else if (!strcmp(op, "Finish")) {
			if (f) f->last = i;
			f = NULL;
		} else if (!strcmp(op, "Entry")) {
			entry = xstrdup(tk(&t, 1));
		} else if (f && !strcmp(op, "Call") && !strcmp(tk(&t, 1), "Pointer")) {
			if (!indirect) indirect = fn_get(".indirect");
			add_call(f, indirect);
		} else if (f && !strcmp(op, "Call")) {
			want(&t, 1, "Function");
			c = fn_get(tk(&t, 2));
			if (!c->refline) c->refline = (int)cur_line;
			add_call(f, c);
		} else if (f && !strcmp(op, "Address")) {
			want(&t, 1, "Function");
			c = fn_get(tk(&t, 2));
			if (!c->refline) c->refline = (int)cur_line;
			for (j = 0; j < ntaken && taken[j] != c; j++) ;
			if (j == ntaken) {
				taken = xrealloc(taken, (unsigned long)(ntaken + 1) * sizeof *taken);
				taken[ntaken++] = c;
			}
		} else if (f && !strcmp(op, "Allocate")) {
			f->anyalloc = 1;
			if (!is_number(tk(&t, 2))) f->dyn = 1;
		}
	}
	if (indirect)
		for (i = 0; i < ntaken; i++) add_call(indirect, taken[i]);
	for (i = 0; i < nfns; i++) {
		int k;

		f = fns[i];
		if (!f->defined && !f->external && f->refline) {
			cur_line = (unsigned)f->refline;
			fail("call to undefined function '%s'", f->name);
		}
		for (k = 0; k < f->ncalls; k++)
			if (reach(f->calls[k], f)) { f->rec = 1; break; }
		f->usefb = f->dyn || (f->rec && f->anyalloc);
	}
	cur_line = 0;
	if (!entry) fail("no Entry function (is there a main?)");
	f = fn_find(entry);
	if (!f || !f->defined) fail("the Entry function '%s' is not defined", entry);
}



void fn_add_local (Fn *f, const char *name, int isd) {
	if (fn_local(f, name) >= 0) return;
	f->lname = xrealloc(f->lname, (unsigned long)(f->nl + 1) * sizeof *f->lname);
	f->lw = xrealloc(f->lw, (unsigned long)(f->nl + 1) * sizeof *f->lw);
	f->lreg = xrealloc(f->lreg, (unsigned long)(f->nl + 1) * sizeof *f->lreg);
	f->ldw = xrealloc(f->ldw, (unsigned long)(f->nl + 1) * sizeof *f->ldw);
	f->lname[f->nl] = xstrdup(name);
	f->lw[f->nl] = 0;
	f->lreg[f->nl] = -1;
	f->ldw[f->nl] = isd;
	f->nl++;
}

/* does a numeric literal fit in a word? (the others are never kept in registers) */
int lit_fits (const char *s) {
	long long v = strtoll(s, NULL, 10);

	return v >= -2147483648LL && v <= 4294967295LL;
}

/* how much one use counts for, by the number of loops around it */
long use_weight (int depth) {
	const long w[] = { 1, 10, 100, 1000 };

	return w[depth > 3 ? 3 : depth];
}


int const_reg (const char *text) {
	int i;

	if (!cur || !cur->planned) return -1;
	for (i = 0; i < cur->nk; i++)
		if (!strcmp(cur->kname[i], text)) return cur->kreg[i];
	return -1;
}

void fn_add_const (Fn *f, const char *text, long w) {
	int i;

	for (i = 0; i < f->nk; i++)
		if (!strcmp(f->kname[i], text)) { f->kw[i] += w; return; }
	if (f->nk == MAXCONSTS) return;
	f->kname = xrealloc(f->kname, (unsigned long)(f->nk + 1) * sizeof *f->kname);
	f->kw = xrealloc(f->kw, (unsigned long)(f->nk + 1) * sizeof *f->kw);
	f->kreg = xrealloc(f->kreg, (unsigned long)(f->nk + 1) * sizeof *f->kreg);
	f->kname[f->nk] = xstrdup(text);
	f->kw[f->nk] = w;
	f->kreg[f->nk++] = -1;
}

/* find f's locals and count how much each is used */
void plan_uses (Fn *f) {
	Toks t = {0};
	int n = f->last - f->first + 1, i, j, k, nlab = 0;
	int *depth = xmalloc((unsigned long)n * sizeof *depth);
	int *labat = xmalloc((unsigned long)n * sizeof *labat);
	char **labname = xmalloc((unsigned long)n * sizeof *labname);
	Hdr h;

	memset(depth, 0, (unsigned long)n * sizeof *depth);
	for (i = f->first; i <= f->last; i++) {
		size_t len;

		cur_line = (unsigned)i + 1;
		tokenize(lines[i], &t);
		if (t.n == 0) continue;
		len = strlen(t.v[0]);
		if (i == f->first && !strcmp(t.v[0], "Function")) {
			parse_hdr(&t, &h);
			for (j = 0; j < h.nparams; j++) fn_add_local(f, h.pname[j], is64(h.ptype[j]));
		} else if (!strcmp(t.v[0], "Define")) {
			fn_add_local(f, t.v[t.n - 1],
				is64(classify(&t, !strcmp(tk(&t, 1), "Constant") ? 2 : 1, t.n - 1)));
		} else if (t.n == 1 && len > 1 && t.v[0][len - 1] == ':') {
			labname[nlab] = xstrdup(t.v[0]);
			labname[nlab][len - 1] = 0;
			labat[nlab++] = i - f->first;
		}
	}
	/* a jump back to a label earlier on puts everything in between in a loop */
	for (i = f->first; i <= f->last; i++) {
		tokenize(lines[i], &t);
		if (t.n < 2 || strcmp(t.v[0], "Goto")) continue;
		for (j = 0; j < nlab; j++) {
			if (strcmp(labname[j], t.v[1])) continue;
			if (labat[j] <= i - f->first)
				for (k = labat[j]; k <= i - f->first; k++) depth[k]++;
			break;
		}
	}
	for (i = f->first; i <= f->last; i++) {
		tokenize(lines[i], &t);
		if (t.n == 0 || !strcmp(t.v[0], "Define") || !strcmp(t.v[0], "Function")) continue;
		for (j = 1; j < t.n; j++) {
			k = fn_local(f, t.v[j]);
			if (k >= 0) f->lw[k] += use_weight(depth[i - f->first]);
		}
		if (depth[i - f->first] > 0 && strcmp(f->name, ".init")) {
			for (j = 1; j < t.n; j++)
				if (fn_local(f, t.v[j]) < 0 && is_garray(t.v[j]))
					fn_add_const(f, t.v[j], use_weight(depth[i - f->first]));
		}
		if (depth[i - f->first] > 0) {		/* literals that would be loaded on every pass */
			const char *op = t.v[0], *c[2] = {NULL, NULL};

			if (!strcmp(op, "Goto") && t.n == 6 && strcmp(t.v[4], "==") && strcmp(t.v[4], "!=")) { c[0] = t.v[3]; c[1] = t.v[5]; }
			else if (!strcmp(op, "Compare") && t.n == 6) { c[0] = t.v[1]; c[1] = t.v[3]; }
			else if ((!strcmp(op, "Divide") || !strcmp(op, "Modulo")) && t.n == 6) c[0] = t.v[3];
			else if (!strcmp(op, "Shift") && t.n == 7) c[0] = t.v[4];
			else if (!strcmp(op, "Store") && t.n == 4) c[0] = t.v[1];
			for (j = 0; j < 2; j++)
				if (c[j] && is_number(c[j]) && lit_fits(c[j]) && fn_local(f, c[j]) < 0)
					fn_add_const(f, c[j], use_weight(depth[i - f->first]));
		}
	}
	cur_line = 0;
	free(depth);
	free(labat);
	for (i = 0; i < nlab; i++) free(labname[i]);
	free(labname);
}

void plan_live (Fn *f) {
	Toks t = {0};
	int n = f->last - f->first + 1, nb = (f->nl + 7) / 8 + 1, i, j, k, nlab = 0, changed;
	unsigned char *use = xmalloc((unsigned long)n * (unsigned long)nb);
	unsigned char *def = xmalloc((unsigned long)n * (unsigned long)nb);
	unsigned char *in = xmalloc((unsigned long)n * (unsigned long)nb);
	unsigned char *out = xmalloc((unsigned long)n * (unsigned long)nb);
	int *labat = xmalloc((unsigned long)n * sizeof *labat);
	int *tgt = xmalloc((unsigned long)n * sizeof *tgt);	/* where line i jumps to, or -1 */
	char *fall = xmalloc((unsigned long)n);			/* can line i go on to the next one? */
	char **labname = xmalloc((unsigned long)n * sizeof *labname);

	memset(use, 0, (unsigned long)n * (unsigned long)nb);
	memset(def, 0, (unsigned long)n * (unsigned long)nb);
	memset(in, 0, (unsigned long)n * (unsigned long)nb);
	memset(out, 0, (unsigned long)n * (unsigned long)nb);
	for (i = 0; i < n; i++) { tgt[i] = -1; fall[i] = 1; }
	for (i = 0; i < n; i++) {
		size_t len;

		tokenize(lines[f->first + i], &t);
		if (t.n == 0) continue;
		len = strlen(t.v[0]);
		if (t.n == 1 && len > 1 && t.v[0][len - 1] == ':') {
			labname[nlab] = xstrdup(t.v[0]);
			labname[nlab][len - 1] = 0;
			labat[nlab++] = i;
		}
	}
	for (i = 0; i < n; i++) {
		int arrow = -1;
		unsigned char *u = use + (unsigned long)i * (unsigned long)nb, *d = def + (unsigned long)i * (unsigned long)nb;

		cur_line = (unsigned)(f->first + i) + 1;
		tokenize(lines[f->first + i], &t);
		if (t.n == 0) continue;
		if (!strcmp(t.v[0], "Define") || !strcmp(t.v[0], "Function") || !strcmp(t.v[0], "Initialize") ||
		    !strcmp(t.v[0], "Finish") || !strcmp(t.v[0], "External")) continue;
		for (j = 0; j < t.n; j++) if (!strcmp(t.v[j], "->")) { arrow = j; break; }
		for (j = 1; j < t.n; j++) {
			k = fn_local(f, t.v[j]);
			if (k < 0) continue;
			if (arrow >= 0 && j > arrow) SETBIT(d, k);
			else SETBIT(u, k);
		}
		if (!strcmp(t.v[0], "Return")) fall[i] = 0;
		if (!strcmp(t.v[0], "Goto") && t.n >= 2) {
			for (j = 0; j < nlab; j++)
				if (!strcmp(labname[j], t.v[1])) { tgt[i] = labat[j]; break; }
			if (tgt[i] < 0) fail("jump to unknown label '%s'", t.v[1]);	/* the main pass would too */
			if (t.n == 2) fall[i] = 0;
		}
	}
	cur_line = 0;
	do {
		changed = 0;
		for (i = n - 1; i >= 0; i--) {
			unsigned char *o = out + (unsigned long)i * (unsigned long)nb, *l = in + (unsigned long)i * (unsigned long)nb;
			unsigned char *u = use + (unsigned long)i * (unsigned long)nb, *d = def + (unsigned long)i * (unsigned long)nb;

			for (k = 0; k < nb; k++) {
				unsigned char want = 0, nl_;

				if (fall[i] && i + 1 < n) want |= in[(unsigned long)(i + 1) * (unsigned long)nb + (unsigned long)k];
				if (tgt[i] >= 0) want |= in[(unsigned long)tgt[i] * (unsigned long)nb + (unsigned long)k];
				o[k] = want;
				nl_ = (unsigned char)(u[k] | (want & (unsigned char)~d[k]));
				if (nl_ != l[k]) { l[k] = nl_; changed = 1; }
			}
		}
	} while (changed);
	/* keep what is live after each call, less what the call itself writes */
	for (i = 0; i < n; i++) {
		unsigned char *keep;

		tokenize(lines[f->first + i], &t);
		if (t.n == 0 || strcmp(t.v[0], "Call")) continue;
		keep = xmalloc((unsigned long)nb);
		for (k = 0; k < nb; k++)
			keep[k] = (unsigned char)(out[(unsigned long)i * (unsigned long)nb + (unsigned long)k] &
			    (unsigned char)~def[(unsigned long)i * (unsigned long)nb + (unsigned long)k]);
		f->clline = xrealloc(f->clline, (unsigned long)(f->ncl + 1) * sizeof *f->clline);
		f->cllive = xrealloc(f->cllive, (unsigned long)(f->ncl + 1) * sizeof *f->cllive);
		f->clline[f->ncl] = f->first + i;
		f->cllive[f->ncl++] = keep;
	}
	free(use); free(def); free(in); free(out); free(labat); free(tgt); free(fall);
	for (i = 0; i < nlab; i++) free(labname[i]);
	free(labname);
}

/* the locals worth saving around the call on this line of IR (NULL: all of them) */
unsigned char *live_after (Fn *f, int line) {
	int i;

	for (i = 0; i < f->ncl; i++)
		if (f->clline[i] == line) return f->cllive[i];
	return NULL;
}

int must_save (Sym *s, unsigned char *live) {
	int k;

	if (!live) return s->used;
	k = fn_local(cur, s->name);
	return k < 0 ? s->used : BIT(live, k);
}

long item_weight (Fn *f, int x) {
	if (x >= 0) return f->lw[x];
	return x == -1 ? RA_WEIGHT : f->kw[-2 - x];
}

/* one thing wanting a register: local or constant x of function fn */
typedef struct Want {
	long weight;
	int fn, x;	/* x as for item_weight; seq keeps the sort stable */
	int seq;
} Want;

static int want_cmp (const void *a, const void *b) {
	const Want *x = a, *y = b;

	if (x->weight != y->weight) return x->weight > y->weight ? -1 : 1;
	return x->seq - y->seq;
}

void plan_regs (void) {
	Want *w;
	unsigned long long *taken;
	unsigned *dtaken;
	unsigned char *rel;
	int i, j, n = 0, total = 0;

	for (i = 0; i < nfns; i++) fns[i]->ra_reg = -1;
	if (!regalloc) return;
	for (i = 0; i < nfns; i++) {
		Fn *f = fns[i];

		if (!f->defined || !f->hasbody || f->last < f->first) continue;
		plan_uses(f);
		plan_live(f);
		f->mask = 0;
		f->dmask = 0;
		f->planned = 1;
		total += f->nl + f->nk + 1;
	}

	rel = xmalloc((unsigned long)nfns * (unsigned long)nfns + 1);
	for (i = 0; i < nfns; i++)
		for (j = 0; j < nfns; j++)
			rel[i * nfns + j] = i != j && fns[i]->planned && fns[j]->planned &&
			    (reach(fns[i], fns[j]) || reach(fns[j], fns[i]));

	w = xmalloc((unsigned long)(total + 1) * sizeof *w);
	for (i = 0; i < nfns; i++) {
		Fn *f = fns[i];
		int x;

		if (!f->planned) continue;
		/* locals, then the return address, then constants */
		for (x = 0; x < f->nl + 1 + f->nk; x++) {
			int item = x < f->nl ? x : x == f->nl ? -1 : -2 - (x - f->nl - 1);

			if (item >= 0 && f->lw[item] <= 0) continue;
			w[n].fn = i;
			w[n].x = item;
			w[n].seq = n;
			w[n].weight = item_weight(f, item);
			n++;
		}
	}
	qsort(w, (size_t)n, sizeof *w, want_cmp);

	taken = xmalloc((unsigned long)(nfns + 1) * sizeof *taken);
	dtaken = xmalloc((unsigned long)(nfns + 1) * sizeof *dtaken);
	memset(taken, 0, (unsigned long)(nfns + 1) * sizeof *taken);
	memset(dtaken, 0, (unsigned long)(nfns + 1) * sizeof *dtaken);

	for (i = 0; i < n; i++) {
		int fn = w[i].fn, x = w[i].x, r;
		int dbl = x >= 0 && fns[fn]->ldw[x];
		Fn *f = fns[fn];

		if (dbl) {
			for (r = DREG_FIRST; r <= DREG_LAST; r++)
				if (!((dtaken[fn] | f->dmask) >> r & 1)) break;
			if (r > DREG_LAST) continue;
			f->dmask |= 1u << r;
			for (j = 0; j < nfns; j++)
				if (rel[fn * nfns + j]) dtaken[j] |= 1u << r;
		} else {
			for (r = REG_FIRST; r <= REG_LAST; r++)
				if (!((taken[fn] | f->mask) >> r & 1)) break;
			if (r > REG_LAST) continue;
			f->mask |= 1ULL << r;
			for (j = 0; j < nfns; j++)
				if (rel[fn * nfns + j]) taken[j] |= 1ULL << r;
		}
		if (x == -1) f->ra_reg = r;
		else if (x < 0) f->kreg[-2 - x] = r;
		else f->lreg[x] = r;
	}
	free(taken);
	free(dtaken);
	free(rel);
	free(w);
}


/* operands */

/* where a value is: 'l'iteral, 'r'egister or 'h' (a word of memory) */
char kind (Opnd o) {
	return o.lit ? 'l' : o.sym->reg >= 0 ? 'r' : 'h';
}

char skind (Sym *d) {
	return d->reg >= 0 ? 'r' : 'h';
}

/* an operand as assembler text, in the form that kind() names */
char *otext (Opnd o) {
	if (o.lit) return (char *)o.text;
	if (o.sym->reg >= 0) return xsprintf("r%d", o.sym->reg);
	return o.sym->label;
}

char *stext (Sym *d) {
	return d->reg >= 0 ? xsprintf("r%d", d->reg) : d->label;
}

/* a scratch register (r1 - r4), as an operand */
Opnd scratch (int r) {
	Sym sc[REG_LAST + 1];
	Opnd o = {0};

	sc[r].reg = r;
	sc[r].label = sc[r].name = "";
	o.sym = &sc[r];
	return o;
}

Opnd litopnd (const char *text) {
	Opnd o = {0};

	o.lit = 1;
	o.text = text;
	return o;
}

/* a copy of the operand in register r */
void ld (int r, Opnd o) {
	if (o.lit) ins("loadlr %s, r%d", o.text, r);
	else if (o.sym->reg >= 0) {
		if (o.sym->reg != r) ins("loadrr r%d, r%d", o.sym->reg, r);
	} else ins("loadhr %s, r%d", o.sym->label, r);
}

/* a register that holds the operand: its own, or scratch after loading it */
int rd (Opnd o, int scr) {
	if (o.lit) {
		int r = const_reg(o.text);

		if (r >= 0) return r;
	} else if (o.sym->reg >= 0) {
		return o.sym->reg;
	} else if (is_garray(o.sym->name) && fn_local(cur, o.sym->name) < 0 && const_reg(o.sym->name) >= 0) {
		return const_reg(o.sym->name);
	}
	ld(scr, o);
	return scr;
}

/* the register to work out d in: its own, or scratch (then st() it) */
int wr (Sym *d, int scr) {
	return d->reg >= 0 ? d->reg : scr;
}

/* r into d */
void st (int r, Sym *d) {
	if (d->reg >= 0) {
		if (d->reg != r) ins("loadrr r%d, r%d", r, d->reg);
	} else {
		ins("loadrh r%d, %s", r, d->label);
	}
}

void mov (Opnd a, Sym *d) {
	if (!a.lit && a.sym == d) return;
	if (!a.lit && a.sym->reg >= 0 && a.sym->reg == d->reg) return;
	ins("load%c%c %s, %s", kind(a), skind(d), otext(a), stext(d));
}

void push (Opnd o) {
	ins("push%c %s", kind(o), otext(o));
}

void push_sym (Sym *s) {
	if (is64(s->type)) {		/* low word first, so the high word comes off first */
		if (s->reg >= 0) {
			ins("dwloaddrr d%d, r1, r2", s->reg);
		} else {
			ins("dwloadhd %s, d0", s->label);
			ins("dwloaddrr d0, r1, r2");
		}
		ins("pushr r2");
		ins("pushr r1");
		return;
	}
	ins("push%c %s", skind(s), stext(s));
}

void pop_sym (Sym *s) {
	if (is64(s->type)) {		/* uses r1 and r2 */
		ins("popr r1");
		ins("popr r2");
		ins("dwloadrrd r1, r2, d%d", s->reg >= 0 ? s->reg : 0);
		if (s->reg < 0) ins("dwloaddh d0, %s", s->label);
		return;
	}
	ins("pop%c %s", skind(s), stext(s));
}

/* the literals that live in registers, at the start of a function */
void emit_consts (void) {
	int i;

	for (i = 0; i < cur->nk; i++)
		if (cur->kreg[i] >= 0) {
			if (is_garray(cur->kname[i]) && fn_local(cur, cur->kname[i]) < 0)
				ins("loadhr %s, r%d", lookup(cur->kname[i])->label, cur->kreg[i]);
			else
				ins("loadlr %s, r%d", cur->kname[i], cur->kreg[i]);
		}
}

/* instructions */

int is_uns (Opnd a, Opnd b) {
	return (!a.lit && a.sym->uns) || (!b.lit && b.sym->uns);
}

/* is the operand the literal n? */
int lit_is (Opnd o, long long n) {
	return o.lit && is_number(o.text) && strtoll(o.text, NULL, 10) == n;
}

/* the negation of a literal, as assembler text (words wrap around) */
char *negate_lit (const char *text) {
	return xsprintf("%u", 0u - (unsigned)strtoll(text, NULL, 10));
}

char *dhi (Opnd o) {
	return xsprintf("%u", (unsigned)(o.dv >> 32));
}

char *dlo (Opnd o) {
	return xsprintf("%u", (unsigned)(o.dv & 0xFFFFFFFFULL));
}

/* d<r> = o */
char *dtext (Sym *s) {
	return s->reg >= 0 ? xsprintf("d%d", s->reg) : s->label;
}

/* d<r> = o */
void dld (int r, Opnd o) {
	if (o.lit) {
		ins("dwloadlld %s, %s, d%d", dhi(o), dlo(o), r);
	} else if (o.sym->reg >= 0) {
		if (o.sym->reg != r) ins("dwloaddd d%d, d%d", o.sym->reg, r);
	} else {
		ins("dwloadhd %s, d%d", o.sym->label, r);
	}
}

int drd (Opnd o, int scr) {
	if (!o.lit && o.sym->reg >= 0) return o.sym->reg;
	dld(scr, o);
	return scr;
}

int dwr (Sym *d, int scr) {
	return d->reg >= 0 ? d->reg : scr;
}

/* d = a */
void dmov (Opnd a, Sym *d) {
	if (a.lit) {
		ins("dwload%s %s, %s, %s", d->reg >= 0 ? "lld" : "llh", dhi(a), dlo(a), dtext(d));
		return;
	}
	if (a.sym == d || (a.sym->reg >= 0 && a.sym->reg == d->reg)) return;
	ins("dwload%c%c %s, %s", a.sym->reg >= 0 ? 'd' : 'h', d->reg >= 0 ? 'd' : 'h', dtext(a.sym), dtext(d));
}

/* d = d<r> */
/* d = d<r> */
void dstr (int r, Sym *d) {
	if (d->reg >= 0) {
		if (d->reg != r) ins("dwloaddd d%d, d%d", r, d->reg);
	} else {
		ins("dwloaddh d%d, %s", r, d->label);
	}
}

int dcnt (Opnd b) {
	if (b.isw) {
		ins("dwloadrd r%d, d1", rd(b, 1));
		return 1;
	}
	return drd(b, 1);
}

/* d = a op b */
void binop_d (int op, Opnd a, Opnd b, Sym *d) {
	const char *n = d->type == T_DOUBLE ? fpname[op] : dwname[op];
	int rr = dwr(d, 2);

	if (!n) fail("this operation does not apply to a Double");
	if (d->type == T_DWORD && (op == DIV || op == MOD) && is_uns(a, b)) n = op == DIV ? "udwdiv" : "udwmod";

	if (!a.lit && b.lit && alu[op].comm) {		/* only a literal may come first */
		Opnd x = a;

		a = b;
		b = x;
	}
	if (a.lit && b.lit) {
		ins("%slld %s, %s, %s, %s, d%d", n, dhi(a), dlo(a), dhi(b), dlo(b), rr);
	} else if (a.lit) {
		int rb = dcnt(b);

		ins("%sldd %s, %s, d%d, d%d", n, dhi(a), dlo(a), rb, rr);
	} else if (b.lit) {
		int ra = drd(a, 0);

		ins("%sdld d%d, %s, %s, d%d", n, ra, dhi(b), dlo(b), rr);
	} else {
		int ra = drd(a, 0), rb = dcnt(b);

		ins("%sddd d%d, d%d, d%d", n, ra, rb, rr);
	}
	dstr(rr, d);
}

/* d = -a, or ~a */
void unop_d (int neg, Opnd a, Sym *d) {
	int rr, f = d->type == T_DOUBLE;

	if (f && !neg) fail("Not does not apply to a Double");
	if (a.lit) {
		a.dv = f ? a.dv ^ FPSIGN : neg ? 0 - a.dv : ~a.dv;
		dmov(a, d);
		return;
	}
	rr = dwr(d, 1);
	if (f) ins("dwxorldd 0x80000000, 0, d%d, d%d", drd(a, 0), rr);	/* 0 - x would turn -0.0 into +0.0 */
	else if (neg) ins("dwsubldd 0, 0, d%d, d%d", drd(a, 0), rr);
	else ins("dwnotdd d%d, d%d", drd(a, 0), rr);
	dstr(rr, d);
}

void dcmp (Opnd a, Opnd b, int uns) {
	const char *n = uns ? "udwcmp" : "dwcmp";

	if (a.lit && !b.lit) {
		ins("%sldr %s, %s, d%d, r3", n, dhi(a), dlo(a), drd(b, 1));
	} else if (b.lit) {
		ins("%sdlr d%d, %s, %s, r3", n, drd(a, 0), dhi(b), dlo(b));
	} else {
		int ra = drd(a, 0), rb = drd(b, 1);

		ins("%sddr d%d, d%d, r3", n, ra, rb);
	}
}

/* the packed comparison of two Doubles into r3 */
void fcmp (Opnd a, Opnd b) {
	if (a.lit && !b.lit) {
		ins("fpdwcmpldr %s, %s, d%d, r3", dhi(a), dlo(a), drd(b, 1));
	} else if (b.lit) {
		ins("fpdwcmpdlr d%d, %s, %s, r3", drd(a, 0), dhi(b), dlo(b));
	} else {
		int ra = drd(a, 0), rb = drd(b, 1);

		ins("fpdwcmpddr d%d, d%d, r3", ra, rb);
	}
}

void push_arg (Opnd o) {
	if (!o.isd) {
		push(o);
	} else if (o.lit) {
		ins("pushl %s", dlo(o));
		ins("pushl %s", dhi(o));
	} else {
		ins("dwloaddrr d%d, r1, r2", drd(o, 0));
		ins("pushr r2");
		ins("pushr r1");
	}
}

/* the words that n values take on the stack */
int count_words (Opnd *v, int n) {
	int i, w = 0;

	for (i = 0; i < n; i++) w += v[i].isd ? 2 : 1;
	return w;
}

void binop (int op, Opnd a, Opnd b, Sym *d) {
	int uns = (op == DIV || op == MOD) && is_uns(a, b);	/* before the operands are rewritten */

	/* x + 1 and x - 1 back into x: bump it in place */
	if ((op == ADD || op == SUB) && !a.lit && a.sym == d && lit_is(b, 1)) {
		ins("%s%c %s", op == ADD ? "inc" : "dec", skind(d), stext(d));
		return;
	}
	if (op == ADD && !b.lit && b.sym == d && lit_is(a, 1)) {
		ins("inc%c %s", skind(d), stext(d));
		return;
	}
	/* every mix of literal, register and memory sources has its own form */
	ins("%s%c%c%c %s, %s, %s", uns ? (op == DIV ? "udiv" : "umod") : alu[op].base,
	    kind(a), kind(b), skind(d), otext(a), otext(b), stext(d));
}

/* the bit of cmprrr's result that says whether a OP b */
int cmpbit (const char *op) {
	if (!strcmp(op, "==")) return 0;
	if (!strcmp(op, "!=")) return 1;
	if (!strcmp(op, ">")) return 2;
	if (!strcmp(op, "<")) return 4;
	if (!strcmp(op, ">=")) return 6;
	if (!strcmp(op, "<=")) return 8;
	if (!strcmp(op, "!>")) return 3;
	if (!strcmp(op, "!<")) return 5;
	if (!strcmp(op, "!>=")) return 7;
	if (!strcmp(op, "!<=")) return 9;
	fail("unknown comparison '%s'", op);
}

/* bits are counted from the most significant end */
void cmp_result (int bit, Sym *d) {
	int rr;

	ins("loadlr %d, r4", 31 - bit);
	rr = wr(d, 3);
	ins("rshiftrrr r3, r4, r%d", rr);
	if (bit) ins("andlrr 1, r%d, r%d", rr, rr);	/* bit 0 shifts all the way down on its own */
	st(rr, d);
}

/* bits are counted from the most significant end */
void compare (Opnd a, const char *op, Opnd b, Sym *d) {
	int bit = cmpbit(op);
	const char *cmp = is_uns(a, b) ? "ucmp" : "cmp";

	if (a.lit && !b.lit) {
		ins("%slrr %s, r%d, r3", cmp, a.text, rd(b, 2));
	} else if (b.lit && !a.lit) {
		ins("%srlr r%d, %s, r3", cmp, rd(a, 1), b.text);
	} else {
		int ra = rd(a, 1), rb = rd(b, 2);

		ins("%srrr r%d, r%d, r3", cmp, ra, rb);
	}
	cmp_result(bit, d);
}

void compare_d (Opnd a, const char *op, Opnd b, Sym *d) {
	int bit = cmpbit(op);

	if (bit == 3 || bit == 5 || bit == 7 || bit == 9) fail("'%s' only compares Doubles", op);
	dcmp(a, b, is_uns(a, b));
	cmp_result(bit, d);
}

void compare_f (Opnd a, const char *op, Opnd b, Sym *d) {
	int bit = cmpbit(op);

	fcmp(a, b);
	cmp_result(bit, d);
}

void branch (const char *lab, Opnd a, const char *op, Opnd b) {
	int bit = cmpbit(op), ra, rb, uns = is_uns(a, b);

	if (bit == 3 || bit == 5 || bit == 7 || bit == 9) fail("'%s' only compares Doubles", op);

	if (bit < 2) {
		const char *eq = bit == 0 ? "fjmpe" : "fjmpne";

		if (a.lit && !b.lit) { Opnd s = a; a = b; b = s; }
		ra = rd(a, 1);
		if (lit_is(b, 0) && bit == 0) {
			ins("fjmpzrl r%d, %s", ra, lab);
		} else if (lit_is(b, 0)) {
			ins("fjmpnzrl r%d, %s", ra, lab);
		} else if (b.lit) {
			ins("%srll r%d, %s, %s", eq, ra, b.text, lab);
		} else {
			rb = rd(b, 2);
			ins("%srrl r%d, r%d, %s", eq, ra, rb, lab);
		}
		return;
	}
	/* > and >= have jumps of their own; a < b is b > a, and a <= b is b >= a */
	if (bit == 4 || bit == 8) {
		Opnd s = a;

		a = b;
		b = s;
		bit = bit == 4 ? 2 : 6;
	}
	/* compare and jump in one; only the right side may be a literal */
	const char *jump = bit == 2 ? (uns ? "fujmpgr" : "fjmpgr") : (uns ? "fujmpger" : "fjmpger");

	if (a.lit && !b.lit) {
		ins("%s %s, r%d, r3", uns ? "ucmplrr" : "cmplrr", a.text, rd(b, 2));
		ins("%s r3, %s", bit == 2 ? "jmpgrl" : "jmpgerl", lab);
		return;
	}
	ra = rd(a, 1);
	if (b.lit && const_reg(b.text) < 0) {
		ins("%sll r%d, %s, %s", jump, ra, b.text, lab);
	} else {
		rb = rd(b, 2);
		ins("%srl r%d, r%d, %s", jump, ra, rb, lab);
	}
}

void branch_d (const char *lab, Opnd a, const char *op, Opnd b) {
	int bit = cmpbit(op), uns = is_uns(a, b);

	if (bit == 3 || bit == 5 || bit == 7 || bit == 9) fail("'%s' only compares Doubles", op);

	/* a < b is b > a, and a <= b is b >= a */
	if (bit == 4 || bit == 8) {
		Opnd x = a;

		a = b;
		b = x;
		bit = bit == 4 ? 2 : 6;
	}
	dcmp(a, b, uns);
	ins("%s r3, %s", bit == 0 ? "jmperl" : bit == 1 ? "jmpnerl" : bit == 2 ? "jmpgrl" : "jmpgerl", lab);
}

void branch_f (const char *lab, Opnd a, const char *op, Opnd b) {
	int bit = cmpbit(op), neg = bit == 3 || bit == 5 || bit == 7 || bit == 9;
	const char *jump;
	unsigned nskip = 0;

	if (neg) bit--;
	if (bit == 4 || bit == 8) {
		Opnd x = a;

		a = b;
		b = x;
		bit = bit == 4 ? 2 : 6;
	}
	fcmp(a, b);
	jump = bit == 0 ? "jmperl" : bit == 1 ? "jmpnerl" : bit == 2 ? "jmpgrl" : "jmpgerl";
	if (neg) {
		char *skip = mklabel(cur->name, xsprintf("fskip%u", nskip++));

		ins("%s r3, %s", jump, skip);
		ins("jmpl %s", lab);
		label(skip);
	} else {
		ins("%s r3, %s", jump, lab);
	}
}

char *jlab (const char *name) {
	int i;

	for (i = 0; i < njl; i++)
		if (!strcmp(jname[i], name)) return jlabel[i];
	if (njl == cjl) {
		cjl = cjl ? cjl * 2 : 16;
		jname = xrealloc(jname, (unsigned long)cjl * sizeof *jname);
		jlabel = xrealloc(jlabel, (unsigned long)cjl * sizeof *jlabel);
	}
	jname[njl] = xstrdup(name);
	jlabel[njl] = mklabel(cur->name, name);
	return jlabel[njl++];
}

void convert_f (Opnd a, int to, int sgn, Sym *d) {
	if (to == T_DOUBLE) {
		int rr = dwr(d, 2);

		if (a.isf) {
			dmov(a, d);
			return;
		}
		if (!a.isd && !a.lit && (a.sym->type == T_BPTR || waddr(a.sym->type)))
			fail("a pointer cannot be converted into a Double");
		if (a.isd) {				/* a DWord */
			ins("%s d%d, d%d", sgn ? "fpdwitofdd" : "ufpdwitofdd", drd(a, 0), rr);
		} else {
			int ra = rd(a, 1), small = !a.lit && (a.sym->type == T_BYTE || a.sym->type == T_BOOL);

			if (sgn || small) {
				ins("fpdwitofrd r%d, d%d", ra, rr);
			} else {
				ins("dwloadrd r%d, d%d", ra, rr);
				ins("fpdwitofdd d%d, d%d", rr, rr);
			}
		}
		dstr(rr, d);
		return;
	}
	/* a Double into an integer */
	if (to == T_BOOL) fail("a Double cannot be converted into a Boolean (compare it with 0)");
	if (to == T_BPTR || to == T_WPTR || to == T_DPTR) fail("a Double cannot be converted into a pointer");
	if (to == T_DWORD) {
		int rr = dwr(d, 2);

		ins("%s d%d, d%d", sgn ? "fpdwftoidd" : "ufpdwftoidd", drd(a, 0), rr);
		dstr(rr, d);
		return;
	}
	{
		int rr = wr(d, 1);

		if (sgn && to == T_WORD) {
			ins("fpdwftoidr d%d, r%d", drd(a, 0), rr);
		} else {				/* through 64 bits, keeping the low part */
			int ra = drd(a, 0);

			ins("ufpdwftoidd d%d, d1", ra);
			ins("dwloaddr d1, r%d", rr);
			if (to == T_BYTE) ins("andlrr 255, r%d, r%d", rr, rr);
		}
		st(rr, d);
	}
}

void do_convert (Toks *t) {
	int arrow = t->n - 2, end = arrow, to, shift, sgn = 0, bits = 0;
	Opnd a;
	Sym *d;

	want(t, 2, "Into");
	want(t, arrow, "->");
	for (;;) {		/* Aligned, Signed (sign extend a word into a DWord), and Bits (see below) */
		if (end - 1 > 3 && !strcmp(tk(t, end - 1), "Aligned")) end--;
		else if (end - 1 > 3 && !strcmp(tk(t, end - 1), "Signed")) { end--; sgn = 1; }
		else if (end - 1 > 3 && !strcmp(tk(t, end - 1), "Bits")) { end--; bits = 1; }
		else break;
	}
	to = classify(t, 3, end);
	a = aopnd(t->v[1]);
	d = dst(t->v[t->n - 1]);
	if (is64(to) != is64(d->type) || (is64(to) && to != d->type))
		fail("Convert into %s must write %s", is64(to) ? tname(to) : "a word type",
		     is64(to) ? tname(to) : "something that is not a DWord or a Double");
	if (bits) {		/* the same 64 bits, as the other of DWord and Double: no conversion of the number */
		if (!is64(to) || !a.isd) fail("Convert Bits needs a DWord or a Double on both sides");
		dmov(a, d);
		return;
	}
	if (to == T_DOUBLE || a.isf) {
		convert_f(a, to, sgn, d);
		return;
	}
	if (to == T_DWORD) {
		if (a.isd) {
			dmov(a, d);
		} else if (a.lit) {
			unsigned w;

			if (a.wide) fail("constant %s does not fit in a word", a.text);
			w = (unsigned)a.dv;
			a.dv = sgn ? (unsigned long long)(long long)(int)w : (unsigned long long)w;
			dmov(a, d);
		} else {
			int rr = dwr(d, 0);

			ins("dwloadrd r%d, d%d", rd(a, 1), rr);
			if (sgn) {
				ins("dwlshiftdld d%d, 0, 32, d%d", rr, rr);
				ins("dwarshiftdld d%d, 0, 32, d%d", rr, rr);
			}
			dstr(rr, d);
		}
		return;
	}
	if (a.isd) {			/* a DWord into a word type: keep the low word */
		int rr = wr(d, 1);

		if (to == T_BOOL) fail("a DWord cannot be converted into a Boolean (compare it with 0)");
		ins("dwloaddr d%d, r%d", drd(a, 0), rr);
		if (to == T_BYTE) ins("andlrr 255, r%d, r%d", rr, rr);
		st(rr, d);
		return;
	}
	if (a.lit && a.wide) fail("constant %s does not fit in a word", a.text);
	shift = !a.lit && ((a.sym->type == T_BPTR && waddr(to)) ||
			   (waddr(a.sym->type) && to == T_BPTR));
	if (!shift) {
		/* no address change: a copy, or a copy that keeps the low byte */
		if (to == T_BYTE) binop(AND, litopnd("255"), a, d);
		else mov(a, d);
		return;
	}
	{
		int ra = rd(a, 1), rr = wr(d, 1);

		ins("loadlr 2, r2");
		/* byte address to word address, or back */
		ins("%s r%d, r2, r%d", a.sym->type == T_BPTR ? "rshiftrrr" : "lshiftrrr", ra, rr);
		st(rr, d);
	}
}

/* the load half of an indexed access */
void load_indexed (Indexed *x, Sym *d) {
	int rb, ri, rr;
	char k[64] = "";

	if (x->base.sym->type == T_DPTR) {
		if (!is64(d->type)) fail("Load through '%s' must write a DWord or a Double", x->tmp);
		index_parts(x, &rb, &ri, k, sizeof k);
		rr = dwr(d, 0);
		index_ins(x, "dwload", "rrd", rb, ri, rr, k);
		dstr(rr, d);
		return;
	}
	if (is64(d->type)) fail("Load through '%s' must write a word type", x->tmp);
	index_parts(x, &rb, &ri, k, sizeof k);
	rr = wr(d, 3);
	if (x->base.sym->type == T_BPTR) {
		/* clearing it first would lose part of the address */
		if (rr == rb || rr == ri || (x->how && !x->k.lit)) rr = 3;
		ins("loadlr 0, r%d", rr);	/* bloadxrrr only sets the low byte */
		index_ins(x, "bload", "rrr", rb, ri, rr, k);
	} else {
		index_ins(x, "load", "rrr", rb, ri, rr, k);
	}
	st(rr, d);
}

void store_indexed (Indexed *x, const char *value) {
	int rv, rb, ri;
	char k[64] = "";

	if (x->base.sym->type == T_DPTR) {
		rv = drd(wopnd(value), 0);
		index_parts(x, &rb, &ri, k, sizeof k);
		index_ins(x, "dwstore", "drr", rv, rb, ri, k);
		return;
	}
	rv = rd(opnd(value), 3);
	index_parts(x, &rb, &ri, k, sizeof k);
	index_ins(x, x->base.sym->type == T_BPTR ? "bstore" : "store", "rrr", rv, rb, ri, k);
}

void do_load (Toks *t) {
	Opnd p;
	Sym *d;

	need_n(t, 4);
	want(t, 2, "->");
	{
		Indexed *x = find_indexed(t->v[1]);

		if (x) { load_indexed(x, dst(t->v[3])); return; }
	}
	p = opnd(t->v[1]);
	if (p.lit || (p.sym->type != T_BPTR && p.sym->type != T_WPTR && p.sym->type != T_DPTR))
		fail("Load needs a pointer, not '%s'", t->v[1]);
	d = dst(t->v[3]);
	if ((p.sym->type == T_DPTR) != is64(d->type))
		fail("Load through '%s' must write %s", t->v[1], p.sym->type == T_DPTR ? "a DWord or a Double" : "a word type");
	if (p.sym->type == T_DPTR) {
		int rr = dwr(d, 0);

		ins("dwloadfhird r%d, d%d", rd(p, 1), rr);
		dstr(rr, d);
		return;
	}
	{
		int rp = rd(p, 1), rr = wr(d, 2);

		if (p.sym->type == T_BPTR) {
			if (rr == rp) rr = 2;		/* clearing it first would lose the pointer */
			ins("loadlr 0, r%d", rr);	/* bloadfhirr only sets the low byte */
			ins("bloadfhirr r%d, r%d", rp, rr);
		} else {
			ins("loadfhirr r%d, r%d", rp, rr);
		}
		st(rr, d);
	}
}

void do_store (Toks *t) {
	Opnd v, p;

	need_n(t, 4);
	want(t, 2, "Into");
	{
		Indexed *x = find_indexed(t->v[3]);

		if (x) { store_indexed(x, t->v[1]); return; }
	}
	p = opnd(t->v[3]);
	if (p.lit || (p.sym->type != T_BPTR && p.sym->type != T_WPTR && p.sym->type != T_DPTR))
		fail("Store needs a pointer, not '%s'", t->v[3]);
	if (p.sym->type == T_DPTR) {
		int rv = drd(wopnd(t->v[1]), 0);	/* any 64 bits: a DWord or a Double */

		ins("dwloaddfhir d%d, r%d", rv, rd(p, 1));
		return;
	}
	v = opnd(t->v[1]);
	{
		int rv = rd(v, 1), rp = rd(p, 2);

		ins("%s r%d, r%d", p.sym->type == T_BPTR ? "bloadrfhir" : "loadrfhir", rv, rp);
	}
}

/* Allocate Words|Bytes n Aligned Word -> p */
void do_allocate (Toks *t) {
	int bytes = !strcmp(tk(t, 1), "Bytes");
	Opnd n;
	Sym *d;
	int bptr, r = 1;

	need_n(t, 7);
	want(t, 3, "Aligned");
	want(t, 5, "->");
	if (!bytes && strcmp(tk(t, 1), "Words")) fail("Allocate needs Words or Bytes");
	n = opnd(t->v[2]);
	d = dst(t->v[6]);
	if (d->type != T_BPTR && d->type != T_WPTR && d->type != T_DPTR)
		fail("Allocate needs a pointer to put the address in");
	bptr = d->type == T_BPTR;
	if (n.lit && !cur->rec) {
		long w = strtol(n.text, NULL, 10);
		char *l;

		if (bytes) w = (w + 3) / 4;
		if (w < 1) w = 1;
		l = mklabel(cur->name, xsprintf("arr%u", narr++));
		bprintf(&data, "%s: .word x%ld 0\n", l, w);
		ndata += (unsigned long)w;
		r = wr(d, 1);
		if (bptr) ins("mulllr 4, %s, r%d", l, r);	/* a byte address */
		else ins("loadlr %s, r%d", l, r);
	} else {
		ld(2, n);
		if (bytes) {
			ins("addlrr 3, r2, r2");
			ins("loadlr 2, r3");
			ins("rshiftrrr r2, r3, r2");	/* round up to whole words */
		}
		ins("addlrr 1, r63, r1");		/* the first free word */
		ins("addrrr r63, r2, r63");
		if (bptr) ins("mullrr 4, r1, r1");
	}
	st(r, d);
}

void do_vastart (Toks *t) {
	Opnd p;

	need_n(t, 2);
	if (!cur_vb) fail("VaStart in a function that does not take '...'");
	p = opnd(t->v[1]);
	if (p.lit || p.sym->type != T_WPTR) fail("VaStart needs a Word Pointer, not '%s'", t->v[1]);
	ld(1, p);
	ins("loadhr %s, r2", cur_vb->label);
	ins("loadrfhir r2, r1");
	ins("loadhr %s, r2", cur_vn->label);
	ins("addlrr 1, r1, r1");
	ins("loadrfhir r2, r1");
}

/* "text" -> p: put the text in .data and point p at it */
void do_string (Toks *t) {
	const char *s = t->v[0] + 1, *end = t->v[0] + strlen(t->v[0]) - 1;
	unsigned char *b = xmalloc(strlen(s) + 4);
	unsigned long n = 0, i, words;
	char *l;
	Sym *d;

	need_n(t, 3);
	want(t, 1, "->");
	d = dst(t->v[2]);
	while (s < end) {
		if (*s == '\\') { s++; b[n++] = (unsigned char)lex_escape(&s); }
		else b[n++] = (unsigned char)*s++;
	}
	while (n % 4) b[n++] = 0;
	words = n / 4;
	l = mklabel(cur->name, xsprintf("str%u", nstr++));
	for (i = 0; i < words; i++) {
		unsigned long k;

		bprintf(&data, "%s.word \"", i ? "\t" : xsprintf("%s: ", l));
		for (k = 0; k < 4; k++) {
			unsigned char c = b[i * 4 + k];

			if (c >= 32 && c <= 126 && c != '"' && c != '\\') bputc(&data, (char)c);
			else bprintf(&data, "\\x%02X", c);
		}
		bputs(&data, "\"\n");
	}
	ndata += words;
	free(b);
	{
		int r = wr(d, 1);

		ins("mulllr 4, %s, r%d", l, r);		/* a byte address */
		st(r, d);
	}
}

void emit_return (int n, Opnd *v) {
	int i;

	if (cur_vb) {
		ins("loadhr %s, r63", cur_vb->label);	/* free any Allocate */
		ins("loadhr %s, r2", cur_vn->label);
		ins("subrrr r63, r2, r63");		/* and the extra arguments nobody read */
	} else if (cur_fb) {
		ins("loadhr %s, r63", cur_fb);		/* free any Allocate */
	}
	for (i = n - 1; i >= 0; i--) push_arg(v[i]);
	ins("pushl %d", count_words(v, n));		/* the count is in words */
	if (cur_ra_reg >= 0) {
		ins("jmpr r%d", cur_ra_reg);
	} else {
		ins("loadhr %s, r1", cur_ra);
		ins("jmpr r1");
	}
}

void do_return (Toks *t) {
	Opnd v[MAXARGS];
	int n = 0, i, anyd = 0;

	want(t, 1, "(");
	want(t, t->n - 1, ")");
	if (!(t->n == 4 && !strcmp(t->v[2], "None"))) {
		for (i = 2; i < t->n - 1; i += 2) {
			int rt = n < cur->nrtypes ? cur->rtype[n] : -1;

			if (n == MAXARGS) fail("too many return values");
			if (is64(rt)) {
				v[n] = topnd(t->v[i], rt);
			} else if (rt >= 0) {
				v[n] = opnd(t->v[i]);
			} else {
				v[n] = aopnd(t->v[i]);
				if (v[n].lit && v[n].wide) fail("constant %s does not fit in a word", t->v[i]);
			}
			anyd |= v[n].isd;
			n++;
			if (i + 1 < t->n - 1) want(t, i + 1, ",");
		}
	}
	for (i = 0; i < cur->nrtypes; i++) anyd |= is64(cur->rtype[i]);
	if (anyd && n != cur->nrtypes) fail("'%s' returns %d value(s), not %d", cur->name, cur->nrtypes, n);
	emit_return(n, v);
}

/* Call Function f (args) -> dests */
void do_call (Toks *t) {
	Opnd args[MAXARGS];
	Sym *dsts[MAXARGS];
	int dw[MAXARGS] = {0};
	int na = 0, nd = 0, i, save, anyd = 0;
	Fn *c, icall;
	char *ret, *rvt[MAXARGS] = {0}, *rvl[MAXARGS] = {0};
	unsigned char *live = NULL;
	int ind = !strcmp(tk(t, 1), "Pointer");
	Opnd fp = {0};

	if (ind) {		/* Call Pointer p (types returned) (types taken) (args) [-> dests] */
		int j, k, var = 0;

		fp = opnd(tk(t, 2));
		want(t, 3, "(");
		for (j = 4; j < t->n && strcmp(t->v[j], ")"); j++) ;
		want(t, j + 1, "(");
		for (k = j + 2; k < t->n && strcmp(t->v[k], ")"); k++) ;
		want(t, k + 1, "(");
		memset(&icall, 0, sizeof icall);
		icall.name = "(function pointer)";
		icall.have_sig = 1;
		icall.rtype = xmalloc((unsigned long)t->n * sizeof *icall.rtype);
		icall.ptype = xmalloc((unsigned long)t->n * sizeof *icall.ptype);
		icall.nrtypes = type_list(t, 4, j, icall.rtype, NULL);
		icall.nptypes = type_list(t, j + 2, k, icall.ptype, &var);
		c = &icall;
		i = k + 2;
	} else {
		want(t, 1, "Function");
		c = fn_get(tk(t, 2));
		want(t, 3, "(");
		i = 4;
	}
	if (strcmp(tk(t, i), ")")) {
		for (;;) {
			int pt = c->have_sig && na < c->nptypes ? c->ptype[na] : -1;

			if (na == MAXARGS) fail("too many arguments");
			if (is64(pt)) {
				args[na] = topnd(tk(t, i), pt);
			} else if (pt >= 0) {
				args[na] = opnd(tk(t, i));
			} else {
				args[na] = aopnd(tk(t, i));
				if (args[na].lit && args[na].wide) fail("constant %s does not fit in a word", tk(t, i));
			}
			na++;
			i++;
			if (!strcmp(tk(t, i), ",")) { i++; continue; }
			break;
		}
	}
	want(t, i++, ")");
	if (i < t->n) {
		want(t, i++, "->");
		for (;;) {
			int rt = c->have_sig && nd < c->nrtypes ? c->rtype[nd] : -1;
			Sym *s = strcmp(tk(t, i), "_") ? dst(tk(t, i)) : NULL;

			if (nd == MAXARGS) fail("too many return values");
			if (s && rt >= 0 && (is64(rt) != is64(s->type) || (is64(rt) && rt != s->type)))
				fail("result %d of '%s' does not match the type of '%s'", nd + 1, c->name, s->name);
			dsts[nd] = s;
			dw[nd] = s ? is64(s->type) : is64(rt);
			anyd |= dw[nd];
			nd++;
			i++;
			if (!strcmp(tk(t, i), ",")) { i++; continue; }
			break;
		}
	}
	if (i != t->n) fail("malformed Call instruction");

	/* the callee may run this function again and reuse its locals */
	save = reach(ind ? indirect : c, cur);
	if (save) {
		live = live_after(cur, (int)cur_line - 1);
		for (i = 0; i < ltab.n; i++)
			if (is64(ltab.v[i]->type) && must_save(ltab.v[i], live)) anyd = 1;
		for (i = 0; i < ltab.n; i++)
			if (must_save(ltab.v[i], live)) push_sym(ltab.v[i]);
		if (cur_ra_reg >= 0) ins("pushr r%d", cur_ra_reg);
		else ins("pushh %s", cur_ra);
		if (cur_fb) ins("pushh %s", cur_fb);
	}
	for (i = na - 1; i >= 0; i--) push_arg(args[i]);
	ins("pushl %d", count_words(args, na));		/* the count is in words */
	ret = mklabel(cur->name, xsprintf("ret%u", nret++));
	ins("pushl %s", ret);
	if (ind && !fp.lit && kind(fp) == 'h') ins("jmph %s", otext(fp));
	else if (ind) ins("jmpr r%d", rd(fp, 1));		/* the pointer is a code address, in a register or loaded into r1 */
	else ins("jmpl %s", c->label);
	label(ret);
	ins("popr r1");					/* the return count */
	if (nd == 0) {
		ins("subrrr r63, r1, r63");		/* drop whatever came back */
	} else if (!save) {
		for (i = 0; i < nd; i++) {
			if (dsts[i]) pop_sym(dsts[i]);
			else if (dw[i]) { ins("popr r1"); ins("popr r1"); }
			else ins("popr r1");
		}
	} else {
		for (i = 0; i < nd; i++) {
			if (!anyd && i < 3) {
				ins("popr r%d", 2 + i);
			} else {
				rvt[i] = mklabel(cur->name, xsprintf("rv%u", nrv++));
				bprintf(&data, "%s: .word 0\n", rvt[i]);
				ndata++;
				ins("poph %s", rvt[i]);
				if (dw[i]) {
					rvl[i] = mklabel(cur->name, xsprintf("rv%u", nrv++));
					bprintf(&data, "%s: .word 0\n", rvl[i]);
					ndata++;
					ins("poph %s", rvl[i]);
				}
			}
		}
	}
	if (save) {
		if (cur_fb) ins("poph %s", cur_fb);
		if (cur_ra_reg >= 0) ins("popr r%d", cur_ra_reg);
		else ins("poph %s", cur_ra);
		for (i = ltab.n - 1; i >= 0; i--)
			if (must_save(ltab.v[i], live)) pop_sym(ltab.v[i]);
		for (i = 0; i < nd; i++) {		/* only now, or the restore would undo them */
			if (!dsts[i]) continue;
			if (dw[i]) {
				ins("loadhr %s, r1", rvt[i]);
				ins("loadhr %s, r2", rvl[i]);
				int rr = dwr(dsts[i], 0);

				ins("dwloadrrd r1, r2, d%d", rr);
				dstr(rr, dsts[i]);
			} else if (!anyd && i < 3) {
				st(2 + i, dsts[i]);
			} else {
				ins("loadhr %s, r1", rvt[i]);
				st(1, dsts[i]);
			}
		}
	}
}

int cmp_is_f (const char *a, const char *b) {
	return is_fsym(a) || is_fsym(b);
}

int cmp_is_d (const char *a, const char *b) {
	return is_dsym(a) || is_dsym(b) || (is_number(a) && !lit_fits(a)) || (is_number(b) && !lit_fits(b));
}

void stmt (Toks *t) {
	const char *op = t->v[0];
	size_t n = strlen(op);

	if (op[0] == '"') {
		do_string(t);
	} else if (t->n == 1 && op[n - 1] == ':') {
		char *name = xstrdup(op);

		name[n - 1] = 0;
		label(jlab(name));
		free(name);
	} else if (!strcmp(op, "Add") || !strcmp(op, "Multiply") || !strcmp(op, "And") ||
		!strcmp(op, "Or") || !strcmp(op, "Xor")) {
		int k = !strcmp(op, "Add") ? ADD : !strcmp(op, "Multiply") ? MUL :
			!strcmp(op, "And") ? AND : !strcmp(op, "Or") ? OR : XOR;
		Sym *d;

		need_n(t, 6);
		want(t, 2, ",");
		want(t, 4, "->");
		d = dst(t->v[5]);
		if (is64(d->type)) binop_d(k, topnd(t->v[1], d->type), topnd(t->v[3], d->type), d);
		else binop(k, opnd(t->v[1]), opnd(t->v[3]), d);
	} else if (!strcmp(op, "Subtract")) {
		Sym *d;

		need_n(t, 6);			/* Subtract b From a -> d */
		want(t, 2, "From");
		want(t, 4, "->");
		d = dst(t->v[5]);
		if (is64(d->type)) binop_d(SUB, topnd(t->v[3], d->type), topnd(t->v[1], d->type), d);
		else binop(SUB, opnd(t->v[3]), opnd(t->v[1]), d);
	} else if (!strcmp(op, "Divide") || !strcmp(op, "Modulo")) {
		int k = op[0] == 'D' ? DIV : MOD;
		Sym *d;

		need_n(t, 6);
		want(t, 2, "By");
		want(t, 4, "->");
		d = dst(t->v[5]);
		if (is64(d->type)) binop_d(k, topnd(t->v[1], d->type), topnd(t->v[3], d->type), d);
		else binop(k, opnd(t->v[1]), opnd(t->v[3]), d);
	} else if (!strcmp(op, "Offset")) {
		need_n(t, 6);			/* Offset p By i -> d */
		want(t, 2, "By");
		want(t, 4, "->");
		binop(ADD, opnd(t->v[1]), opnd(t->v[3]), dst(t->v[5]));
	} else if (!strcmp(op, "Shift")) {
		int k;
		Sym *d;

		need_n(t, 7);			/* Shift Left a By b -> d */
		want(t, 3, "By");
		want(t, 5, "->");
		k = !strcmp(t->v[1], "Left") ? SHL : !strcmp(t->v[1], "Right") ? SHR :
		    !strcmp(t->v[1], "ArithmeticRight") ? SAR : -1;
		if (k < 0) fail("Shift needs Left, Right or ArithmeticRight");
		d = dst(t->v[6]);
		if (d->type == T_DOUBLE) fail("Shift does not apply to a Double");
		if (d->type == T_DWORD) {
			Opnd b = aopnd(t->v[4]);		/* the count may be a word */

			if (!b.lit) {
				if (b.sym->type == T_BPTR || waddr(b.sym->type)) fail("'%s' is not a shift count", t->v[4]);
				b.isw = !b.isd;
			}
			binop_d(k, dopnd(t->v[2]), b, d);
		} else {
			binop(k, opnd(t->v[2]), opnd(t->v[4]), d);
		}
	} else if (!strcmp(op, "Negate") || !strcmp(op, "Not")) {
		Opnd a;
		Sym *d;
		int neg = op[0] == 'N' && op[1] == 'e';

		need_n(t, 4);
		want(t, 2, "->");
		d = dst(t->v[3]);
		if (is64(d->type)) {
			unop_d(neg, topnd(t->v[1], d->type), d);
		} else {
			a = opnd(t->v[1]);
			if (neg) binop(SUB, litopnd("0"), a, d);
			else ins("not%c%c %s, %s", kind(a), skind(d), otext(a), stext(d));
		}
	} else if (!strcmp(op, "Move")) {
		Opnd a;
		Sym *d;

		need_n(t, 4);
		want(t, 2, "->");
		d = dst(t->v[3]);
		if (is64(d->type)) {
			a = topnd(t->v[1], d->type);
			dmov(a, d);
		} else {
			a = opnd(t->v[1]);
			mov(a, d);
		}
	} else if (!strcmp(op, "Convert")) {
		do_convert(t);
	} else if (!strcmp(op, "Load")) {
		do_load(t);
	} else if (!strcmp(op, "Store")) {
		do_store(t);
	} else if (!strcmp(op, "Allocate")) {
		do_allocate(t);
	} else if (!strcmp(op, "VaStart")) {
		do_vastart(t);
	} else if (!strcmp(op, "Compare")) {
		need_n(t, 6);			/* Compare a OP b -> d */
		want(t, 4, "->");
		if (cmp_is_f(t->v[1], t->v[3]))
			compare_f(fopnd(t->v[1]), t->v[2], fopnd(t->v[3]), dst(t->v[5]));
		else if (cmp_is_d(t->v[1], t->v[3]))
			compare_d(dopnd(t->v[1]), t->v[2], dopnd(t->v[3]), dst(t->v[5]));
		else
			compare(opnd(t->v[1]), t->v[2], opnd(t->v[3]), dst(t->v[5]));
	} else if (!strcmp(op, "Goto")) {
		if (t->n == 2) {
			ins("jmpl %s", jlab(t->v[1]));
		} else {
			need_n(t, 6);		/* Goto L If a OP b */
			want(t, 2, "If");
			if (cmp_is_f(t->v[3], t->v[5]))
				branch_f(jlab(t->v[1]), fopnd(t->v[3]), t->v[4], fopnd(t->v[5]));
			else if (cmp_is_d(t->v[3], t->v[5]))
				branch_d(jlab(t->v[1]), dopnd(t->v[3]), t->v[4], dopnd(t->v[5]));
			else
				branch(jlab(t->v[1]), opnd(t->v[3]), t->v[4], opnd(t->v[5]));
		}
	} else if (!strcmp(op, "Address")) {
		Sym *d;

		need_n(t, 5);			/* Address Function f -> p */
		want(t, 1, "Function");
		want(t, 3, "->");
		d = dst(t->v[4]);
		if (is64(d->type)) fail("'%s' is %s and cannot hold the address of a function", d->name, tname(d->type));
		mov(litopnd(fn_get(t->v[2])->label), d);
	} else if (!strcmp(op, "Call")) {
		do_call(t);
	} else if (!strcmp(op, "Return")) {
		do_return(t);
	} else {
		fail("unknown instruction '%s'", op);
	}
}

/* whole functions */

void begin_body (Fn *f) {
	cur = f;
	forget_indexed();
	forget_sums();
	ltab.n = 0;
	njl = 0;
	nret = narr = nstr = 0;
	cur_ra_reg = f->planned ? f->ra_reg : -1;
	cur_ra = NULL;
	if (cur_ra_reg < 0) {
		cur_ra = mklabel(f->name, "ra");
		bprintf(&data, "%s: .word 0\n", cur_ra);
		ndata++;
	}
	cur_fb = NULL;
	cur_vb = cur_vn = NULL;
	if (f->usefb) {
		cur_fb = mklabel(f->name, "fb");
		bprintf(&data, "%s: .word 0\n", cur_fb);
		ndata++;
	}
	label(f->label);
	if (cur_ra_reg >= 0) ins("popr r%d", cur_ra_reg);	/* the return address */
	else ins("poph %s", cur_ra);
	ins("popr r1");					/* the argument count */
}

void fn_begin (Toks *t) {
	Hdr h;
	int i;

	parse_hdr(t, &h);
	begin_body(fn_get(h.name));
	for (i = 0; i < h.nparams; i++) {
		Sym *p = sym_add(&ltab, cur->name, h.pname[i], h.ptype[i], h.puns[i]);

		if (p->type == T_DWORD) {	/* high word first. r1 still holds the argument count */
			int rr = dwr(p, 0);

			ins("popr r2");
			ins("popr r3");
			ins("dwloadrrd r2, r3, d%d", rr);
			dstr(rr, p);
		} else {
			pop_sym(p);
		}
	}
	if (h.variadic) {
		/* extra args sit on the stack */
		cur_vb = sym_add(&ltab, cur->name, ".vb", T_WORD, 0);
		cur_vn = sym_add(&ltab, cur->name, ".vn", T_WORD, 0);
		ins("loadrh r63, %s", cur_vb->label);
		ins("addlrr %s, r1, r2", negate_lit(xsprintf("%d", h.npw)));
		ins("loadrh r2, %s", cur_vn->label);
	}
	if (cur_fb) ins("loadrh r63, %s", cur_fb);	/* where Allocate starts from */
	emit_consts();
}

#define START2 "_start_2"	/* defined by libt (libt/start/start2.asm), not by irtoasm */
#define START3 "_start_3"	/* likewise */

/* the code that runs first: _start_2 (from libt) sets up the runtime, then Initialize runs the
   global initializers (which may call into the runtime), then _start_3 (from libt), which runs main */
char *emit_start (void) {
	Fn *init = fn_find(".init"), *m = fn_find(entry);
	char *l0 = mklabel("", "start"), *lr = mklabel("", "start_r"), *li = mklabel("", "start_i"),
		*lm = mklabel("", "start_m");
	char *rb[3] = {0};
	int i, k;

	if (report)
		for (i = 0; i < 3; i++) {
			rb[i] = mklabel("", xsprintf("rb%d", i));
			bprintf(&data, "%s: .word 0\n", rb[i]);
			ndata++;
		}
	label(l0);
	/* the runtime comes first so that global initializers can use it */
	ins("pushl 0");
	ins("pushl %s", lr);
	ins("jmpl %s", START2);
	label(lr);
	ins("popr r1");
	if (init && init->defined) {
		ins("pushl 0");
		ins("pushl %s", li);
		ins("jmpl %s", init->label);
		label(li);
		ins("popr r1");
	}
	/* main is not called from here. _start_3, which libt provides, is entered with the address
	   of the entry function as its one argument, and calls it so that it returns to lm */
	ins("pushl %s", m->label);
	ins("pushl 1");
	ins("pushl %s", lm);
	ins("jmpl %s", START3);
	label(lm);
	ins("popr r1");
	if (report) {
		for (k = 0; k < m->nrets; k++) {
			ins("popr r0");
			for (i = 0; i < 3; i++) ins("loadlh 0, %s", rb[i]);
			ins("loadlr %s, r1", rb[0]);
			ins("loadlr 3, r2");
			ins("intl 2");			/* number to text; r0 = words */
			ins("loadrr r0, r1");
			ins("loadlr %s, r0", rb[0]);
			ins("intl 0");			/* print it */
			ins("printl \"\\n\\0\\0\\0\"");
		}
	}
	/* each word main returns is one 4 byte result: a {byte address, length} pair */
	if (!report && m->nrets > 0) {
		char *pairs = mklabel("", "res_p"), *vals = mklabel("", "res_v");
		/* one block, so that the pairs stay contiguous */
		bprintf(&data, "%s: .word x%d 0\n", pairs, 2 * m->nrets);
		ndata += 2 * m->nrets;
		for (k = 0; k < m->nrets; k++) {
			bprintf(&data, "%s%d: .word 0\n", vals, k);
			ndata++;
			ins("popr r0");
			ins("loadrh r0, %s%d", vals, k);
			ins("loadlr %s%d, r1", vals, k);
			ins("addrrr r1, r1, r1");		/* word to byte address */
			ins("addrrr r1, r1, r1");
			ins("loadlr %s, r2", pairs);
			ins("addlrr %d, r2, r2", 2 * k);
			ins("loadrfhir r1, r2");
			ins("addlrr 1, r2, r2");
			ins("loadlr 4, r1");
			ins("loadrfhir r1, r2");
		}
		ins("loadlr %s, r0", pairs);
		ins("loadlr %d, r1", m->nrets);
		ins("intl 14");
	}
	ins("halt");
	return l0;
}

void forget_indexed (void) {
	nix = 0;
}

Indexed *find_indexed (const char *tmp) {
	int i;

	for (i = 0; i < nix; i++)
		if (!strcmp(ixv[i].tmp, tmp)) return &ixv[i];
	return NULL;
}

/* instructions that only write the destination named after "->" */
int keeps_values (const char *op) {
	static const char *ok[] = { "Add", "Subtract", "Multiply", "Divide", "Modulo",
		"And", "Or", "Xor", "Shift", "Negate", "Not", "Move", "Convert",
		"Compare", "Offset", "Load", "Store", "Define", NULL };
	int i;

	for (i = 0; ok[i]; i++)
		if (!strcmp(op, ok[i])) return 1;
	return 0;
}

int can_index (const char *tmp) {
	Toks t = {0};
	char *base = NULL, *index = NULL;
	int i, j, live = 0, global = 0, ok = 1;

	for (i = cur->first; ok && i <= cur->last; i++) {
		const char *op, *dest;
		int uses = 0, at = 0;

		tokenize(lines[i], &t);
		if (t.n == 0 || !strcmp(t.v[0], "Define")) continue;
		op = t.v[0];
		for (j = 1; j < t.n; j++)
			if (!strcmp(t.v[j], tmp)) { uses++; at = j; }
		dest = t.n > 2 && !strcmp(t.v[t.n - 2], "->") ? t.v[t.n - 1] : "";

		if (uses == 1 && !strcmp(op, "Offset") && t.n == 6 && at == 5) {
			Opnd p = opnd(t.v[1]), x = opnd(t.v[3]);

			/* a literal index gains nothing */
			if (lvol[i] || is_vol(t.v[1]) || is_vol(t.v[3]) ||
			    p.lit || x.lit || x.isd || p.sym->type != dst(tmp)->type ||
			    x.sym->type == T_BPTR || waddr(x.sym->type) || is64(x.sym->type)) {
				ok = 0;
				break;
			}
			free(base);
			free(index);
			base = xstrdup(t.v[1]);
			index = xstrdup(t.v[3]);
			global = fn_local(cur, base) < 0 || fn_local(cur, index) < 0;
			live = 1;
			continue;
		}
		if (uses) {
			/* the address itself must not be stored or loaded into */
			ok = live && uses == 1 &&
			    ((!strcmp(op, "Load") && t.n == 4 && at == 1) ||
			     (!strcmp(op, "Store") && t.n == 4 && at == 3));
		}
		/* a label, jump or call ends the stretch we can vouch for, as does
		 * writing p or i, or any store while one of them lives in memory */
		if (live && (!keeps_values(op) || !strcmp(dest, base) || !strcmp(dest, index) ||
		    (global && !strcmp(op, "Store"))))
			live = 0;
	}
	free(base);
	free(index);
	tfree(&t);
	return ok;
}

Sum *find_sum (const char *tmp) {
	int i;

	for (i = 0; i < nsum; i++)
		if (!strcmp(sumv[i].tmp, tmp)) return &sumv[i];
	return NULL;
}

void forget_sums (void) {
	nsum = 0;
}

/* a word that isn't a pointer to bytes */
int plain_word (Opnd o) {
	if (o.lit) return 1;
	return !o.isd && o.sym->type != T_BPTR && !waddr(o.sym->type) && !is64(o.sym->type);
}

/* opnd() rejects a number too wide for a word, which ordinary code generation
 * may still accept, so leave those alone */
int narrow (const char *text) {
	long long v;

	if (!isdigit((unsigned char)text[0]) && text[0] != '-') return 1;
	v = strtoll(text, NULL, 0);
	return v >= -0x7FFFFFFFLL && v <= 0x7FFFFFFFLL;
}

/* split a sum into its parts, putting the literal if any in k */
int parse_sum (Toks *t, char **a, char **k, const char **how) {
	char num[24];
	Opnd x, y;

	if (t->n == 6 && !strcmp(t->v[2], ",") && !strcmp(t->v[4], "->") &&
	    (!strcmp(t->v[0], "Add") || !strcmp(t->v[0], "Multiply"))) {
		*how = t->v[0][0] == 'A' ? "add" : "mul";
		if (!narrow(t->v[1]) || !narrow(t->v[3])) return 0;
		x = opnd(t->v[1]);
		y = opnd(t->v[3]);
		if (!plain_word(x) || !plain_word(y) || (x.lit && y.lit)) return 0;
		if (is_vol(t->v[1]) || is_vol(t->v[3])) return 0;
		*a = xstrdup(t->v[x.lit ? 3 : 1]);
		*k = xstrdup(t->v[x.lit ? 1 : 3]);
		return 1;
	}
	if (t->n == 6 && !strcmp(t->v[0], "Subtract") && !strcmp(t->v[2], "From")) {
		if (!narrow(t->v[1]) || !narrow(t->v[3])) return 0;
		x = opnd(t->v[3]);
		y = opnd(t->v[1]);
		if (x.lit || !y.lit || !plain_word(x)) return 0;
		/* only plain decimal can be negated here */
		if (strspn(t->v[1], "0123456789") != strlen(t->v[1])) return 0;
		if (is_vol(t->v[3])) return 0;
		snprintf(num, sizeof num, "-%s", t->v[1]);
		*how = "add";
		*a = xstrdup(t->v[3]);
		*k = xstrdup(num);
		return 1;
	}
	return 0;
}

/* from the sum at line: is there one Offset using x, whose accesses all see a
 * and k as they were here? */
int sum_reaches (int line, const char *x, const char *a, const char *k) {
	Toks t = {0};
	char *q = NULL;
	int global = fn_local(cur, a) < 0 || (!opnd(k).lit && fn_local(cur, k) < 0);
	int i, j, dirty = 0, ok = 0;

	for (i = line + 1; i <= cur->last; i++) {
		const char *dest;
		int usesx = 0, usesq = 0;

		tokenize(lines[i], &t);
		if (t.n == 0 || !strcmp(t.v[0], "Define")) continue;
		for (j = 1; j < t.n; j++) {
			usesx += !strcmp(t.v[j], x);
			usesq += q && !strcmp(t.v[j], q);
		}
		dest = t.n > 2 && !strcmp(t.v[t.n - 2], "->") ? t.v[t.n - 1] : "";

		if (!q && usesx) {
			if (dirty || usesx != 1 || strcmp(t.v[0], "Offset") || t.n != 6 ||
			    strcmp(t.v[3], x)) break;
			q = xstrdup(t.v[5]);
			if (q[0] != '.' || fn_local(cur, q) < 0 || !can_index(q)) break;
			ok = 1;
			continue;
		}
		if (q && !strcmp(dest, q)) break;	/* the same pair, again */
		if (usesq && dirty) { ok = 0; break; }
		if (!keeps_values(t.v[0])) break;
		if (!strcmp(dest, a) || !strcmp(dest, k) || !strcmp(dest, x) ||
		    (global && !strcmp(t.v[0], "Store")))
			dirty = 1;
		if (!q && dirty) break;
	}
	free(q);
	tfree(&t);
	return ok;
}

/* every mention of x is a sum that reaches an Offset, or that Offset */
int can_sum (const char *x) {
	Toks t = {0};
	int i, j, sums = 0, offsets = 0, ok = 1;

	for (i = cur->first; ok && i <= cur->last; i++) {
		char *a = NULL, *k = NULL;
		const char *how;
		int uses = 0;

		tokenize(lines[i], &t);
		if (t.n == 0 || !strcmp(t.v[0], "Define")) continue;
		for (j = 1; j < t.n; j++) uses += !strcmp(t.v[j], x);
		if (!uses) continue;
		if (uses == 1 && !lvol[i] && !strcmp(t.v[t.n - 1], x) && parse_sum(&t, &a, &k, &how)) {
			sums++;
			ok = strcmp(a, x) && strcmp(k, x) && sum_reaches(i, x, a, k);
		} else if (uses == 1 && !strcmp(t.v[0], "Offset") && t.n == 6 && !strcmp(t.v[3], x)) {
			offsets++;
		} else {
			ok = 0;
		}
		free(a);
		free(k);
	}
	tfree(&t);
	return ok && sums == offsets;
}

/* returns 1 if this sum is left for the access to do */
int try_sum (Toks *t) {
	const char *how, *x;
	char *a, *k;
	Sum *s;
	int type;

	if (t->n < 5 || (strcmp(t->v[0], "Add") && strcmp(t->v[0], "Multiply") &&
	    strcmp(t->v[0], "Subtract"))) return 0;
	x = t->v[t->n - 1];
	if (x[0] != '.' || fn_local(cur, x) < 0) return 0;
	/* looked up by type: these also work on doubles and double words */
	type = dst(x)->type;
	if (type == T_BPTR || waddr(type) || is64(type)) return 0;
	if (!parse_sum(t, &a, &k, &how) || !can_sum(x)) return 0;

	if (!(s = find_sum(x))) {
		if (nsum == csum) {
			csum = csum ? csum * 2 : 16;
			sumv = realloc(sumv, (size_t)csum * sizeof *sumv);
			if (!sumv) fail("out of memory");
		}
		s = &sumv[nsum++];
		s->tmp = xstrdup(x);
	}
	s->a = a;
	s->k = k;
	s->how = how;
	return 1;
}

/* loads the parts of x's address into scratch or home registers */
void index_parts (Indexed *x, int *rb, int *ri, char *k, size_t size) {
	*rb = rd(x->base, 1);
	*ri = rd(x->index, 2);
	if (!x->how) return;
	if (x->k.lit) snprintf(k, size, "%s", x->k.text);
	else snprintf(k, size, "r%d", rd(x->k, 4));
}

/* emit the access, in its plain form or the one that combines the index */
void index_ins (Indexed *x, const char *kind, const char *regs, int a, int b, int c, const char *k) {
	const char *fmt = !strcmp(regs, "rrd") ? "%s%s%sx%s%s r%d, r%d, d%d%s%s" :
	    !strcmp(regs, "drr") ? "%s%s%sx%s%s d%d, r%d, r%d%s%s" : "%s%s%sx%s%s r%d, r%d, r%d%s%s";

	ins(fmt, x->how ? "f" : "", kind, x->how ? x->how : "", regs, x->how ? (x->k.lit ? "l" : "r") : "",
	    a, b, c, x->how ? ", " : "", x->how ? k : "");
}

/* returns 1 if this Offset needs no code of its own */
int try_index (Toks *t) {
	const char *tmp;
	Indexed *x;
	int type;

	if (t->n != 6 || strcmp(t->v[0], "Offset")) return 0;
	tmp = t->v[5];
	if (tmp[0] != '.' || fn_local(cur, tmp) < 0) return 0;
	type = dst(tmp)->type;
	if (type != T_WPTR && type != T_BPTR && type != T_DPTR) return 0;
	if (!can_index(tmp)) return 0;

	if (!(x = find_indexed(tmp))) {
		if (nix == cix) {
			cix = cix ? cix * 2 : 16;
			ixv = realloc(ixv, (size_t)cix * sizeof *ixv);
			if (!ixv) fail("out of memory");
		}
		x = &ixv[nix++];
		x->tmp = xstrdup(tmp);
	}
	x->base = opnd(t->v[1]);
	{
		Sum *sum = find_sum(t->v[3]);

		x->how = sum ? sum->how : NULL;
		x->index = opnd(sum ? sum->a : t->v[3]);
		if (sum) x->k = opnd(sum->k);
	}
	return 1;
}

void gen (void) {
	Toks t = {0};
	int i, infn = 0, from;

	for (i = 0; i < nlines; i++) {
		const char *op;

		cur_line = (unsigned)i + 1;
		tokenize(lines[i], &t);
		if (t.n == 0) continue;
		op = t.v[0];
		if (!strcmp(op, "Entry")) continue;
		if (!strcmp(op, "External") && !strcmp(tk(&t, 1), "Function")) continue;
		if (!strcmp(op, "External") || !strcmp(op, "Define")) {
			/* stuff */
			from = !strcmp(tk(&t, 1), "Constant") ? 2 : 1;
			if (!strcmp(op, "External") && sym_find(&gtab, tk(&t, t.n - 1))) continue;
			sym_add(infn ? &ltab : &gtab, infn ? cur->name : "g", t.v[t.n - 1],
				classify(&t, from, t.n - 1), is_unsigned(&t, from));
		} else if (!strcmp(op, "Initialize")) {
			begin_body(fn_find(".init"));
			emit_consts();
			infn = 1;
		} else if (!strcmp(op, "Function")) {
			fn_begin(&t);
			infn = 1;
		} else if (!strcmp(op, "Finish")) {
			if (!infn) fail("'Finish' without a function");
			if (!strcmp(tk(&t, 1), "Initialize")) emit_return(0, NULL);
			else if (cur->nrets > 0) ins("halt");	/* fell off the end */
			infn = 0;
			cur = NULL;
		} else if (infn) {
			comment(lines[i]);
			vline = lvol[i];
			if (!try_sum(&t) && !try_index(&t)) stmt(&t);
			vline = 0;
		} else {
			fail("'%s' outside of a function", op);
		}
	}
	if (infn) fail("unexpected end of input inside a function");
}

int main (int argc, char **argv) {
	char *start;
	int i;

	for (i = 1; i < argc; i++) {
		if (!strcmp(argv[i], "-r")) {
			report = 1;
		} else if (!strcmp(argv[i], "-n")) {
			regalloc = 0;
		} else {
			fprintf(stderr, "usage: %s [-r] [-n] < file.ir > file.asm\n", argv[0]);
			return 1;
		}
	}
	read_input();
	prescan();
	plan_regs();
	start = emit_start();
	gen();

	if (nused > AS_MAX_LABELS)
		fprintf(stderr, "irtoasm: warning: %d labels, but the assembler allows %d "
			"(raise MAX_LABELS in tools/as/as.h)\n", nused, AS_MAX_LABELS);

	printf("; generated by irtoasm: %lu code words, %lu data words\n", ncode, ndata);
	printf("entry %s\n", start);
	/* compiler data may be reordered, so keep all-zero objects out of the file */
	printf("zeromove\n");
	/* no stack directive: the assembler places the stack after the final code and data */
	printf("\n");
	fputs(bstr(&code), stdout);
	if (ndata) {
		printf("\n.data\n");
		fputs(bstr(&data), stdout);
	}
	return 0;
}
