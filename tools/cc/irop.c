#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "irop.h"

unsigned hashstr (const char *s) {
	unsigned h = 2166136261u;

	while (*s) {
		h ^= (unsigned char)*s++;
		h *= 16777619u;
	}
	return h;
}

void tab_grow (Tab *t) {
	Tab nt;
	int i;

	nt.cap = t->cap ? t->cap * 2 : 64;
	nt.n = 0;
	nt.key = xmalloc((unsigned long)nt.cap * sizeof *nt.key);
	nt.val = xmalloc((unsigned long)nt.cap * sizeof *nt.val);
	memset(nt.key, 0, (unsigned long)nt.cap * sizeof *nt.key);
	for (i = 0; i < t->cap; i++) {
		unsigned h;

		if (!t->key[i]) continue;
		h = hashstr(t->key[i]) & (unsigned)(nt.cap - 1);
		while (nt.key[h]) h = (h + 1) & (unsigned)(nt.cap - 1);
		nt.key[h] = t->key[i];
		nt.val[h] = t->val[i];
		nt.n++;
	}
	free(t->key);
	free(t->val);
	*t = nt;
}

int tab_get (Tab *t, const char *key) {
	unsigned h;

	if (!t->cap) return -1;
	h = hashstr(key) & (unsigned)(t->cap - 1);
	while (t->key[h]) {
		if (!strcmp(t->key[h], key)) return t->val[h];
		h = (h + 1) & (unsigned)(t->cap - 1);
	}
	return -1;
}

void tab_put (Tab *t, const char *key, int val) {
	unsigned h;

	if ((t->n + 1) * 2 > t->cap) tab_grow(t);
	h = hashstr(key) & (unsigned)(t->cap - 1);
	while (t->key[h]) {
		if (!strcmp(t->key[h], key)) {
			t->val[h] = val;
			return;
		}
		h = (h + 1) & (unsigned)(t->cap - 1);
	}
	t->key[h] = xstrdup(key);
	t->val[h] = val;
	t->n++;
}

/* text in: words, ( ) , and "strings" (kept whole), like irtoasm reads it */
void tok_clear (Toks *t) {
	int i;

	for (i = 0; i < t->n; i++) free(t->v[i]);
	t->n = 0;
}

void tok_add (Toks *t, const char *s, unsigned long n) {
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

void tokenize (const char *s, Toks *t) {
	const char *b;

	tok_clear(t);
	while (*s) {
		if (isspace((unsigned char)*s)) { s++; continue; }
		if (*s == '(' || *s == ')' || *s == ',') { tok_add(t, s, 1); s++; continue; }
		b = s;
		if (*s == '"') {
			s++;
			while (*s && *s != '"') s += (*s == '\\' && s[1]) ? 2 : 1;
			if (*s != '"') fail("unterminated string");
			s++;
		} else {
			while (*s && !isspace((unsigned char)*s) && *s != '(' && *s != ')' && *s != ',') s++;
		}
		tok_add(t, b, (unsigned long)(s - b));
	}
}

/* tokens from up to (not including) to, joined by spaces */
char *joinn (Toks *t, int from, int to) {
	Buf b = {0};
	int i;

	for (i = from; i < to; i++) {
		if (i > from) bputc(&b, ' ');
		bputs(&b, t->v[i]);
	}
	return bstr(&b);
}

/* operands */

int is_number (const char *s) {
	if (*s == '-') s++;
	if (!*s) return 0;
	for (; *s; s++) if (!isdigit((unsigned char)*s)) return 0;
	return 1;
}

/* a literal as text; negative numbers are written as such */
char *litstr (uword v) {
	if ((sword)v < 0) return xsprintf("%d", (int)(sword)v);
	return xsprintf("%u", (unsigned)v);
}

Opd mkopd (Fn *f, const char *text) {
	Opd o;

	memset(&o, 0, sizeof o);
	o.text = xstrdup(text);
	o.loc = -1;
	if (is_number(text)) {
		long long v = strtoll(text, NULL, 10);

		if (v >= -2147483648LL && v <= 4294967295LL) {
			o.lit = 1;
			o.val = (uword)v;
		}
	} else if (!strcmp(text, "True")) {
		o.lit = 1;
		o.val = 1;
	} else if (!strcmp(text, "False") || !strcmp(text, "Null")) {
		o.lit = 1;
	} else if (f) {
		o.loc = tab_get(&f->ltab, text);
	}
	return o;
}

Opd mklit (uword v) {
	Opd o;

	memset(&o, 0, sizeof o);
	o.text = litstr(v);
	o.loc = -1;
	o.lit = 1;
	o.val = v;
	return o;
}

int cmpop (const char *s) {
	int i;

	for (i = 0; i < 6; i++) if (!strcmp(s, cmpname[i])) return i;
	return -1;
}
/* the operands an instruction reads, and the ones it writes */

int nreads (Instr *in) {
	switch (in->kind) {
	case K_MOVE: case K_UN: case K_CONVERT: case K_LOAD: case K_ALLOC:
		return 1;
	case K_BIN: case K_COMPARE: case K_BRANCH: case K_STORE:
		return 2;
	case K_CALL: case K_RETURN:
		return in->nargs;
	}
	return 0;
}

Opd *rslot (Instr *in, int i) {
	return (in->kind == K_CALL || in->kind == K_RETURN) ? &in->args[i] : &in->src[i];
}

int nwrites (Instr *in) {
	switch (in->kind) {
	case K_MOVE: case K_BIN: case K_UN: case K_CONVERT: case K_COMPARE:
	case K_LOAD: case K_ALLOC: case K_STRING: case K_ADDR:
		return 1;
	case K_CALL:
		return in->ncdst;
	}
	return 0;
}

Opd *wslot (Instr *in, int i) {
	return in->kind == K_CALL ? &in->cdst[i] : &in->dst;
}

/* parsing */

Instr *newinstr (int kind, const char *line) {
	Instr *in = xmalloc(sizeof *in);

	memset(in, 0, sizeof *in);
	in->kind = kind;
	in->orig = xstrdup(line);
	return in;
}

/* drop a leading "Volatile" token; 1 if there was one */
static int take_volatile (Toks *t) {
	char *first;

	if (t->n < 2 || strcmp(t->v[0], "Volatile")) return 0;
	first = t->v[0];
	memmove(t->v, t->v + 1, (unsigned long)(t->n - 1) * sizeof *t->v);
	t->v[--t->n] = first;	/* parked in the spare slot, so the token is not lost */
	return 1;
}

int add_local (Fn *f, const char *name, char *type, int param) {
	Local *l;

	if (tab_get(&f->ltab, name) >= 0) return -1;
	if (f->nloc == f->cloc) {
		f->cloc = f->cloc ? f->cloc * 2 : 32;
		f->loc = xrealloc(f->loc, (unsigned long)f->cloc * sizeof *f->loc);
	}
	l = &f->loc[f->nloc];
	memset(l, 0, sizeof *l);
	l->name = xstrdup(name);
	l->type = type;
	l->param = param;
	tab_put(&f->ltab, name, f->nloc);
	return f->nloc++;
}

void fn_push (Fn *f, Instr *in) {
	if (f->n == f->cap) {
		f->cap = f->cap ? f->cap * 2 : 64;
		f->v = xrealloc(f->v, (unsigned long)f->cap * sizeof *f->v);
	}
	f->v[f->n++] = in;
}

/* Function (types) name (types names) */
int parse_header (Fn *f, Toks *t) {
	int i, j, s;

	if (t->n < 4 || strcmp(t->v[1], "(")) return 0;
	for (j = 2; j < t->n && strcmp(t->v[j], ")"); j++) ;
	if (j + 2 >= t->n) return 0;
	f->name = xstrdup(t->v[j + 1]);
	if (strcmp(t->v[j + 2], "(") || strcmp(t->v[t->n - 1], ")")) return 0;
	i = j + 3;
	if (i == t->n - 1 || (i + 1 == t->n - 1 && !strcmp(t->v[i], "None"))) return 1;
	for (s = i; i < t->n; i++) {
		if (i == t->n - 1 || !strcmp(t->v[i], ",")) {
			if (i - s < 2) return 0;
			if (add_local(f, t->v[i - 1], joinn(t, s, i - 1), 1) < 0) return 0;
			s = i + 1;
		}
	}
	return 1;
}

/* NULL if the line is not an instruction irop knows */
Instr *parse (Fn *f, const char *line, Toks *t) {
	const char *op = t->v[0];
	int n = t->n, k, i, j;
	Instr *in;

	if (op[0] == '"') {
		if (n != 3 || strcmp(t->v[1], "->")) return NULL;
		in = newinstr(K_STRING, line);
		in->name = xstrdup(op);
		in->dst = mkopd(f, t->v[2]);
		return in;
	}
	if (n == 1 && op[strlen(op) - 1] == ':') {
		in = newinstr(K_LABEL, line);
		in->name = xstrdup(op);
		in->name[strlen(op) - 1] = 0;
		return in;
	}
	if (!strcmp(op, "Define")) {
		int from;

		if (n < 3) return NULL;
		from = !strcmp(t->v[1], "Constant") ? 2 : 1;
		if (n - 1 - from < 1) return NULL;
		in = newinstr(K_DEFINE, line);
		in->name = xstrdup(t->v[n - 1]);
		in->type = joinn(t, from, n - 1);
		in->isconst = from == 2;
		return in;
	}
	if (!strcmp(op, "Move")) {
		if (n != 4 || strcmp(t->v[2], "->")) return NULL;
		in = newinstr(K_MOVE, line);
		in->src[0] = mkopd(f, t->v[1]);
		in->dst = mkopd(f, t->v[3]);
		return in;
	}
	for (k = 0; k < BO_COUNT; k++) {
		if (bo[k].shape == SH_SHIFT) continue;
		if (strcmp(op, bo[k].name)) continue;
		if (n != 6 || strcmp(t->v[2], bo[k].kw) || strcmp(t->v[4], "->")) return NULL;
		in = newinstr(K_BIN, line);
		in->op = k;
		in->src[0] = mkopd(f, t->v[bo[k].shape == SH_FROM ? 3 : 1]);
		in->src[1] = mkopd(f, t->v[bo[k].shape == SH_FROM ? 1 : 3]);
		in->dst = mkopd(f, t->v[5]);
		return in;
	}
	if (!strcmp(op, "Shift")) {
		if (n != 7 || strcmp(t->v[3], "By") || strcmp(t->v[5], "->")) return NULL;
		if (!strcmp(t->v[1], "Left")) k = BO_SHL;
		else if (!strcmp(t->v[1], "Right")) k = BO_SHR;
		else if (!strcmp(t->v[1], "ArithmeticRight")) k = BO_SAR;
		else return NULL;
		in = newinstr(K_BIN, line);
		in->op = k;
		in->src[0] = mkopd(f, t->v[2]);
		in->src[1] = mkopd(f, t->v[4]);
		in->dst = mkopd(f, t->v[6]);
		return in;
	}
	if (!strcmp(op, "Negate") || !strcmp(op, "Not")) {
		if (n != 4 || strcmp(t->v[2], "->")) return NULL;
		in = newinstr(K_UN, line);
		in->op = op[0] == 'N' && op[1] == 'e' ? UO_NEG : UO_NOT;
		in->src[0] = mkopd(f, t->v[1]);
		in->dst = mkopd(f, t->v[3]);
		return in;
	}
	if (!strcmp(op, "Convert")) {
		int end = n - 2;

		if (n < 6 || strcmp(t->v[2], "Into") || strcmp(t->v[end], "->")) return NULL;
		in = newinstr(K_CONVERT, line);
		if (end - 1 > 3 && !strcmp(t->v[end - 1], "Aligned")) {
			in->aligned = 1;
			end--;
		}
		in->type = joinn(t, 3, end);
		in->src[0] = mkopd(f, t->v[1]);
		in->dst = mkopd(f, t->v[n - 1]);
		return in;
	}
	if (!strcmp(op, "Compare")) {
		if (n != 6 || strcmp(t->v[4], "->") || (k = cmpop(t->v[2])) < 0) return NULL;
		in = newinstr(K_COMPARE, line);
		in->op = k;
		in->src[0] = mkopd(f, t->v[1]);
		in->src[1] = mkopd(f, t->v[3]);
		in->dst = mkopd(f, t->v[5]);
		return in;
	}
	if (!strcmp(op, "Goto")) {
		if (n == 2) {
			in = newinstr(K_GOTO, line);
			in->label = xstrdup(t->v[1]);
			return in;
		}
		if (n != 6 || strcmp(t->v[2], "If") || (k = cmpop(t->v[4])) < 0) return NULL;
		in = newinstr(K_BRANCH, line);
		in->op = k;
		in->label = xstrdup(t->v[1]);
		in->src[0] = mkopd(f, t->v[3]);
		in->src[1] = mkopd(f, t->v[5]);
		return in;
	}
	if (!strcmp(op, "Load")) {
		if (n != 4 || strcmp(t->v[2], "->")) return NULL;
		in = newinstr(K_LOAD, line);
		in->src[0] = mkopd(f, t->v[1]);
		in->dst = mkopd(f, t->v[3]);
		return in;
	}
	if (!strcmp(op, "Store")) {
		if (n != 4 || strcmp(t->v[2], "Into")) return NULL;
		in = newinstr(K_STORE, line);
		in->src[0] = mkopd(f, t->v[1]);
		in->src[1] = mkopd(f, t->v[3]);
		return in;
	}
	if (!strcmp(op, "Allocate")) {
		if (n != 7 || strcmp(t->v[3], "Aligned") || strcmp(t->v[4], "Word") ||
			strcmp(t->v[5], "->") || (strcmp(t->v[1], "Words") && strcmp(t->v[1], "Bytes")))
			return NULL;
		in = newinstr(K_ALLOC, line);
		in->type = xstrdup(t->v[1]);
		in->src[0] = mkopd(f, t->v[2]);
		in->dst = mkopd(f, t->v[6]);
		return in;
	}
	if (!strcmp(op, "Address")) {
		if (n != 5 || strcmp(t->v[1], "Function") || strcmp(t->v[3], "->")) return NULL;
		in = newinstr(K_ADDR, line);
		in->name = xstrdup(t->v[2]);
		in->dst = mkopd(f, t->v[4]);
		return in;
	}
	if (!strcmp(op, "Call")) {
		int ind = n > 2 && !strcmp(t->v[1], "Pointer"), e = 0;

		if (ind) {		/* Call Pointer p (types returned) (types taken) (args) */
			if (n < 10 || strcmp(t->v[3], "(")) return NULL;
			for (e = 3; e < n && strcmp(t->v[e], ")"); e++) ;
			if (++e >= n || strcmp(t->v[e], "(")) return NULL;
			for (; e < n && strcmp(t->v[e], ")"); e++) ;
			if (++e >= n || strcmp(t->v[e], "(") || e + 1 >= n) return NULL;
		} else if (n < 5 || strcmp(t->v[1], "Function") || strcmp(t->v[3], "(")) {
			return NULL;
		}
		in = newinstr(K_CALL, line);
		in->args = xmalloc((unsigned long)n * sizeof *in->args);
		in->cdst = xmalloc((unsigned long)n * sizeof *in->cdst);
		if (ind) {
			in->indirect = 1;
			in->sig = joinn(t, 3, e);
			in->args[in->nargs++] = mkopd(f, t->v[2]);
			i = e + 1;
		} else {
			in->name = xstrdup(t->v[2]);
			i = 4;
		}
		if (strcmp(t->v[i], ")")) {
			for (;;) {
				in->args[in->nargs++] = mkopd(f, t->v[i++]);
				if (i >= n) return NULL;
				if (!strcmp(t->v[i], ",")) {
					if (++i >= n) return NULL;
					continue;
				}
				break;
			}
		}
		if (i >= n || strcmp(t->v[i], ")")) return NULL;
		i++;
		if (i < n) {
			if (strcmp(t->v[i], "->")) return NULL;
			i++;
			for (;;) {
				if (i >= n) return NULL;
				in->cdst[in->ncdst++] = mkopd(f, t->v[i++]);
				if (i < n && !strcmp(t->v[i], ",")) {
					i++;
					continue;
				}
				break;
			}
		}
		if (i != n) return NULL;
		return in;
	}
	if (!strcmp(op, "Return")) {
		if (n < 4 || strcmp(t->v[1], "(") || strcmp(t->v[n - 1], ")")) return NULL;
		in = newinstr(K_RETURN, line);
		in->args = xmalloc((unsigned long)n * sizeof *in->args);
		if (n == 4 && !strcmp(t->v[2], "None")) return in;
		for (j = 2; j < n - 1; j += 2) {
			in->args[in->nargs++] = mkopd(f, t->v[j]);
			if (j + 1 < n - 1 && strcmp(t->v[j + 1], ",")) return NULL;
		}
		return in;
	}
	return NULL;
}

int line_unsafe (Toks *t) {
	int i, g;

	for (i = 0; i < t->n; i++) {
		const char *s = t->v[i];

		if (!strcmp(s, "DWord") || !strcmp(s, "Double")) return 1;
		if (is_number(s)) {
			long long v = strtoll(s, NULL, 10);

			if (v < -2147483648LL || v > 4294967295LL) return 1;
		} else if ((g = tab_get(&gtab, s)) >= 0 && (strstr(gtype[g], "DWord") || strstr(gtype[g], "Double"))) {
			return 1;
		}
	}
	return 0;
}

static int opd_volatile (Fn *f, Opd *o) {
	if (o->lit) return 0;
	if (o->loc >= 0) return f->loc[o->loc].vol;
	return tab_get(&vtab, o->text) >= 0;
}

Fn *fn_parse (char **lines, int n) {
	Fn *f = xmalloc(sizeof *f);
	Toks t = {0};
	int i;

	memset(f, 0, sizeof *f);
	f->head = lines[0];
	f->tail = lines[n - 1];
	tokenize(lines[0], &t);
	if (line_unsafe(&t)) {
		if (stats) fprintf(stderr, "irop: left alone, uses DWords or Doubles: %s\n", lines[0]);
		return NULL;
	}
	if (!strcmp(t.v[0], "Function")) {
		if (!parse_header(f, &t)) return NULL;
	} else {
		f->name = xstrdup(t.v[0]);	/* Initialize */
	}
	/* the locals first, so operands can tell them from globals */
	for (i = 1; i < n - 1; i++) {
		int from;

		int vol, loc;

		tokenize(lines[i], &t);
		vol = take_volatile(&t);
		if (line_unsafe(&t)) {
			if (stats) fprintf(stderr, "irop: %s: left alone, uses DWords or Doubles: %s\n", f->name, lines[i]);
			return NULL;
		}
		if (t.n < 3 || strcmp(t.v[0], "Define")) continue;
		from = !strcmp(t.v[1], "Constant") ? 2 : 1;
		if (t.n - 1 - from < 1) return NULL;
		if ((loc = add_local(f, t.v[t.n - 1], joinn(&t, from, t.n - 1), 0)) < 0) return NULL;
		f->loc[loc].vol = vol;
	}
	for (i = 1; i < n - 1; i++) {
		Instr *in;
		int vol, k;

		tokenize(lines[i], &t);
		vol = take_volatile(&t);
		if (t.n == 0) continue;
		in = parse(f, lines[i], &t);
		if (!in) {
			if (stats) fprintf(stderr, "irop: %s: left alone, cannot read: %s\n", f->name, lines[i]);
			return NULL;
		}
		/* an operation on a Volatile variable is Volatile too */
		for (k = 0; k < nreads(in); k++) vol |= opd_volatile(f, rslot(in, k));
		for (k = 0; k < nwrites(in); k++) vol |= opd_volatile(f, wslot(in, k));
		in->vol = vol && in->kind != K_DEFINE;
		fn_push(f, in);
	}
	return f;
}

/* shared by the passes */

void compact (Fn *f) {
	int i, k = 0;

	for (i = 0; i < f->n; i++)
		if (!f->v[i]->dead) f->v[k++] = f->v[i];
	f->n = k;
}

/* the declared type of a variable, or NULL if there is none to know */
const char *opd_type (Fn *f, Opd *o) {
	int i;

	if (o->lit) return NULL;
	if (o->loc >= 0) return f->loc[o->loc].type;
	i = tab_get(&gtab, o->text);
	return i >= 0 ? gtype[i] : NULL;
}

int classify (const char *s) {
	if (!s) return T_UNK;
	if (!strncmp(s, "Unsigned ", 9)) s += 9;	/* only how it is divided and compared */
	else if (!strncmp(s, "Signed ", 7)) s += 7;
	if (!strcmp(s, "Word")) return T_WORD;
	if (!strcmp(s, "Byte")) return T_BYTE;
	if (!strcmp(s, "Boolean")) return T_BOOL;
	if (!strcmp(s, "Byte Pointer")) return T_BPTR;
	if (!strcmp(s, "Word Pointer")) return T_WPTR;
	return T_UNK;
}

void count_refs (Fn *f) {
	int i, k;

	for (i = 0; i < f->nloc; i++) f->loc[i].reads = f->loc[i].writes = 0;
	for (i = 0; i < f->n; i++) {
		Instr *in = f->v[i];

		if (in->dead) continue;
		for (k = 0; k < nreads(in); k++) {
			Opd *o = rslot(in, k);

			if (o->loc >= 0) f->loc[o->loc].reads++;
		}
		for (k = 0; k < nwrites(in); k++) {
			Opd *o = wslot(in, k);

			if (o->loc >= 0) f->loc[o->loc].writes++;
		}
	}
}

void facts_clear (Fn *f) {
	int k;

	for (k = 0; k < f->nact; k++) f->loc[f->act[k]].fkind = F_NONE;
	f->nact = 0;
}

void facts_kill (Fn *f, int loc) {
	int k;

	f->loc[loc].fkind = F_NONE;
	for (k = 0; k < f->nact; k++) {
		Local *a = &f->loc[f->act[k]];

		if (a->fkind == F_COPY && a->fval.loc == loc) a->fkind = F_NONE;
	}
}

void facts_set (Fn *f, int loc, Opd src) {
	Local *l = &f->loc[loc];

	if (l->fkind == F_NONE) {
		if (f->nact == f->cact) {
			f->cact = f->cact ? f->cact * 2 : 32;
			f->act = xrealloc(f->act, (unsigned long)f->cact * sizeof *f->act);
		}
		f->act[f->nact++] = loc;
	}
	l->fkind = src.lit ? F_LIT : F_COPY;
	l->fval = src;
}

/* what is known at a label: only what no path to it can have changed */
void facts_reset (Fn *f) {
	int i;

	facts_clear(f);
	for (i = 0; i < f->nloc; i++)
		if (f->loc[i].konst) facts_set(f, i, f->loc[i].kval);
}

/* what may replace a variable that is read in slot i */
int rclass (Instr *in, int i) {
	switch (in->kind) {
	case K_LOAD: return R_SAME;		/* needs a pointer, of the same kind */
	case K_STORE: return i == 1 ? R_SAME : R_ANY;
	case K_CONVERT: return R_SAME;		/* what it does depends on the type */
	case K_ALLOC: return R_VAR;		/* a literal changes how it allocates */
	}
	return R_ANY;
}

/* a variable declared Unsigned */
int uns_type (const char *type) {
	return type && !strncmp(type, "Unsigned ", 9);
}

int sign_matters (Instr *in) {
	return (in->kind == K_BIN && (in->op == BO_DIV || in->op == BO_MOD)) ||
	       in->kind == K_COMPARE || in->kind == K_BRANCH;
}

int subst (Fn *f, Instr *in, int i) {
	Opd *o = rslot(in, i);
	int cls = rclass(in, i);
	Local *l, *s;

	if (o->loc < 0) return 0;
	l = &f->loc[o->loc];
	if (l->fkind == F_LIT) {
		if (cls != R_ANY) return 0;
		if (sign_matters(in) && uns_type(l->type)) return 0;
		*o = l->fval;
		return 1;
	}
	if (l->fkind == F_COPY) {
		s = &f->loc[l->fval.loc];
		if (cls == R_SAME && strcmp(s->type, l->type)) return 0;
		if (sign_matters(in) && uns_type(s->type) != uns_type(l->type)) return 0;
		*o = l->fval;
		return 1;
	}
	return 0;
}

/* turn an instruction into "Move src -> its destination" */
int make_move (Instr *in, Opd src) {
	in->kind = K_MOVE;
	in->op = 0;
	in->src[0] = src;
	memset(&in->src[1], 0, sizeof in->src[1]);
	in->dirty = 1;
	return 1;
}

int make_bool (Fn *f, Instr *in, int truth) {
	const char *t = in->dst.loc >= 0 ? f->loc[in->dst.loc].type : NULL;

	if (t && !strcmp(t, "Boolean")) return make_move(in, mkopd(NULL, truth ? "True" : "False"));
	return make_move(in, mklit((uword)truth));
}

/* a op b on words, as the VM does it; 0 if it is not safe to do now */
int fold (int op, uword a, uword b, uword *r) {
	switch (op) {
	case BO_ADD: case BO_OFFSET: *r = a + b; return 1;
	case BO_SUB: *r = a - b; return 1;
	case BO_MUL: *r = a * b; return 1;
	case BO_AND: *r = a & b; return 1;
	case BO_OR: *r = a | b; return 1;
	case BO_XOR: *r = a ^ b; return 1;
	case BO_DIV: case BO_MOD:
		if (b == 0 || (a == 0x80000000u && b == 0xFFFFFFFFu)) return 0;	/* faults */
		*r = (uword)(op == BO_DIV ? (sword)a / (sword)b : (sword)a % (sword)b);
		return 1;
	case BO_SHL: if (b >= 32) return 0; *r = a << b; return 1;
	case BO_SHR: if (b >= 32) return 0; *r = a >> b; return 1;
	case BO_SAR:				/* the sign bit is shifted in */
		if (b >= 32) return 0;
		*r = (a >> b) | (((uword)0 - (a >> 31)) << 1 << (31 - b));
		return 1;
	}
	return 0;
}

int cmp_eval (int op, uword ua, uword ub) {
	sword a = (sword)ua, b = (sword)ub;

	switch (op) {
	case CO_EQ: return a == b;
	case CO_NE: return a != b;
	case CO_GT: return a > b;
	case CO_LT: return a < b;
	case CO_GE: return a >= b;
	case CO_LE: return a <= b;
	}
	return 0;
}

/* is "a op b" the same every time? 1 or 0 if so, else -1 */
int decide (Instr *in) {
	Opd *a = &in->src[0], *b = &in->src[1];

	if (a->lit && b->lit) return cmp_eval(in->op, a->val, b->val);
	if (a->loc >= 0 && a->loc == b->loc)
		return in->op == CO_EQ || in->op == CO_GE || in->op == CO_LE;
	return -1;
}

int simplify_bin (Instr *in) {
	Opd l = in->src[0], r = in->src[1];
	int same = l.loc >= 0 && l.loc == r.loc;
	uword v;

	if (l.lit && r.lit)
		return fold(in->op, l.val, r.val, &v) ? make_move(in, mklit(v)) : 0;
	switch (in->op) {
	case BO_ADD:
		if (IS(r, 0)) return make_move(in, l);
		if (IS(l, 0)) return make_move(in, r);
		break;
	case BO_OFFSET:
		if (IS(r, 0)) return make_move(in, l);
		break;
	case BO_SUB:
		if (IS(r, 0)) return make_move(in, l);
		if (same) return make_move(in, mklit(0));
		break;
	case BO_MUL:
		if (IS(r, 1)) return make_move(in, l);
		if (IS(l, 1)) return make_move(in, r);
		if (IS(r, 0) || IS(l, 0)) return make_move(in, mklit(0));
		break;
	case BO_DIV:
		if (IS(r, 1)) return make_move(in, l);
		break;
	case BO_MOD:
		if (IS(r, 1)) return make_move(in, mklit(0));
		break;
	case BO_AND:
		if (IS(r, 0) || IS(l, 0)) return make_move(in, mklit(0));
		if (IS(r, ONES)) return make_move(in, l);
		if (IS(l, ONES)) return make_move(in, r);
		if (same) return make_move(in, l);
		break;
	case BO_OR:
		if (IS(r, 0)) return make_move(in, l);
		if (IS(l, 0)) return make_move(in, r);
		if (IS(r, ONES) || IS(l, ONES)) return make_move(in, mklit(ONES));
		if (same) return make_move(in, l);
		break;
	case BO_XOR:
		if (IS(r, 0)) return make_move(in, l);
		if (IS(l, 0)) return make_move(in, r);
		if (same) return make_move(in, mklit(0));
		break;
	case BO_SHL: case BO_SHR: case BO_SAR:
		if (IS(r, 0)) return make_move(in, l);
		if (IS(l, 0)) return make_move(in, mklit(0));
		break;
	}
	return 0;
}

int simplify_convert (Fn *f, Instr *in) {
	Opd *a = &in->src[0];
	int to = classify(in->type), from;

	if (to == T_UNK) return 0;
	if (a->lit) return make_move(in, to == T_BYTE ? mklit(a->val & 255) : *a);
	if (to == T_BYTE) return 0;
	if (to == T_BPTR || to == T_WPTR) {
		from = classify(opd_type(f, a));
		if (from == T_UNK) return 0;
		if ((from == T_BPTR && to == T_WPTR) || (from == T_WPTR && to == T_BPTR)) return 0;
	}
	return make_move(in, *a);
}

int simplify (Fn *f, Instr *in) {
	uword v;
	int t;

	switch (in->kind) {
	case K_BIN:
		return simplify_bin(in);
	case K_UN:
		if (!in->src[0].lit) return 0;
		v = in->op == UO_NEG ? 0u - in->src[0].val : ~in->src[0].val;
		return make_move(in, mklit(v));
	case K_CONVERT:
		return simplify_convert(f, in);
	case K_COMPARE:
		t = decide(in);
		return t < 0 ? 0 : make_bool(f, in, t);
	case K_BRANCH:
		t = decide(in);
		if (t < 0) return 0;
		if (t) {
			in->kind = K_GOTO;		/* always taken */
			in->dirty = 1;
		} else {
			in->dead = 1;			/* never taken */
		}
		return 1;
	}
	return 0;
}

void find_konst (Fn *f) {
	int i;

	count_refs(f);
	for (i = 0; i < f->nloc; i++) f->loc[i].konst = 0;
	for (i = 0; i < f->n; i++) {
		Instr *in = f->v[i];

		if (in->dead) continue;
		if (in->kind == K_LABEL || in->kind == K_GOTO || in->kind == K_BRANCH || in->kind == K_RETURN) break;
		if (in->kind == K_MOVE && !in->vol && in->src[0].lit && in->dst.loc >= 0 && f->loc[in->dst.loc].writes == 1) {
			f->loc[in->dst.loc].konst = 1;
			f->loc[in->dst.loc].kval = in->src[0];
		}
	}
}

int pass_fwd (Fn *f) {
	int i, k, changed = 0;

	find_konst(f);
	facts_clear(f);
	for (i = 0; i < f->n; i++) {
		Instr *in = f->v[i];

		if (in->dead || in->kind == K_DEFINE) continue;
		if (in->kind == K_LABEL) {
			facts_reset(f);
			continue;
		}
		if (in->vol) {		/* left as written, and nothing is learned from it */
			for (k = 0; k < nwrites(in); k++)
				if (wslot(in, k)->loc >= 0) facts_kill(f, wslot(in, k)->loc);
			if (in->kind == K_GOTO || in->kind == K_RETURN) facts_reset(f);
			continue;
		}
		for (k = 0; k < nreads(in); k++)
			if (subst(f, in, k)) {
				in->dirty = 1;
				changed++;
			}
		changed += simplify(f, in);
		if (in->dead) continue;

		if (in->kind == K_MOVE) {
			Opd *s = &in->src[0];
			int redundant = !s->lit && !strcmp(s->text, in->dst.text);	/* Move x -> x */

			if (in->dst.loc >= 0 && !redundant) {
				Local *d = &f->loc[in->dst.loc];

				if (d->fkind == F_LIT && s->lit && d->fval.val == s->val) redundant = 1;
				if (d->fkind == F_COPY && !s->lit && s->loc == d->fval.loc) redundant = 1;
			}
			if (redundant) {
				in->dead = 1;
				changed++;
				continue;
			}
		}

		for (k = 0; k < nwrites(in); k++) {
			Opd *w = wslot(in, k);

			if (w->loc >= 0) facts_kill(f, w->loc);
		}
		if (in->kind == K_MOVE && in->dst.loc >= 0 && (in->src[0].lit || in->src[0].loc >= 0))
			facts_set(f, in->dst.loc, in->src[0]);
		if (in->kind == K_GOTO || in->kind == K_RETURN) facts_reset(f);
	}
	return changed;
}

int pass_coalesce (Fn *f) {
	int i, j, k, changed = 0;

	compact(f);
	count_refs(f);
	for (i = 1; i < f->n; i++) {
		Instr *m = f->v[i], *p;
		int t, w = -1, nw = 0;
		const char *vt;

		if (m->dead || m->kind != K_MOVE || m->src[0].lit) continue;
		t = m->src[0].loc;
		if (t < 0 || t == m->dst.loc || f->loc[t].reads != 1) continue;
		for (j = i - 1; j >= 0 && f->v[j]->dead; j--) ;
		if (j < 0) continue;
		p = f->v[j];
		if (m->vol || p->vol) continue;
		for (k = 0; k < nwrites(p); k++)
			if (wslot(p, k)->loc == t) {
				w = k;
				nw++;
			}
		if (nw != 1) continue;
		if (p->kind == K_ALLOC) {	/* the kind of pointer it makes depends on the variable */
			vt = opd_type(f, &m->dst);
			if (!vt || strcmp(vt, f->loc[t].type)) continue;
		}
		if (p->kind == K_CALL) {	/* never name a destination twice */
			for (k = 0; k < p->ncdst; k++)
				if (!strcmp(p->cdst[k].text, m->dst.text)) break;
			if (k < p->ncdst) continue;
		}
		*wslot(p, w) = m->dst;
		p->dirty = 1;
		m->dead = 1;
		f->loc[t].reads--;
		f->loc[t].writes--;
		changed++;
	}
	return changed;
}

int removable (Fn *f, Instr *in) {
	int k;

	if (in->vol) return 0;
	switch (in->kind) {
	case K_MOVE: case K_UN: case K_CONVERT: case K_COMPARE: case K_STRING: case K_ADDR:
		break;
	case K_BIN:
		if ((in->op == BO_DIV || in->op == BO_MOD) &&
			!(in->src[1].lit && in->src[1].val != 0 && in->src[1].val != ONES))
			return 0;
		break;
	default:
		return 0;
	}
	for (k = 0; k < nwrites(in); k++) {
		Opd *w = wslot(in, k);

		if (w->loc < 0 || f->loc[w->loc].reads > 0) return 0;
	}
	return 1;
}

int pass_dce (Fn *f) {
	int i, k, any, changed = 0;

	compact(f);
	count_refs(f);
	do {
		any = 0;
		for (i = f->n - 1; i >= 0; i--) {
			Instr *in = f->v[i];

			if (in->dead || !removable(f, in)) continue;
			in->dead = 1;
			for (k = 0; k < nreads(in); k++) {
				Opd *o = rslot(in, k);

				if (o->loc >= 0) f->loc[o->loc].reads--;
			}
			for (k = 0; k < nwrites(in); k++) {
				Opd *o = wslot(in, k);

				if (o->loc >= 0) f->loc[o->loc].writes--;
			}
			any = 1;
			changed++;
		}
	} while (any);

	/* a returned value nobody reads is discarded; if all are, say nothing */
	for (i = 0; i < f->n; i++) {
		Instr *in = f->v[i];
		int dropped = 0, all = 1;

		if (in->dead || in->vol || in->kind != K_CALL) continue;
		for (k = 0; k < in->ncdst; k++) {
			Opd *o = &in->cdst[k];

			if (o->loc >= 0 && f->loc[o->loc].reads == 0) {
				f->loc[o->loc].writes--;
				*o = mkopd(NULL, "_");
				dropped = 1;
			}
			if (strcmp(o->text, "_")) all = 0;
		}
		if (!dropped) continue;
		if (all) in->ncdst = 0;
		in->dirty = 1;
		changed++;
	}

	for (i = 0; i < f->n; i++) {
		Instr *in = f->v[i];
		int l;

		if (in->dead || in->kind != K_DEFINE) continue;
		l = tab_get(&f->ltab, in->name);
		if (l >= 0 && !f->loc[l].vol && f->loc[l].reads == 0 && f->loc[l].writes == 0) {
			in->dead = 1;
			changed++;
		}
	}
	return changed;
}

/* operation fusing */
int same_var (Opd *a, Opd *b) {
	return !a->lit && !b->lit && a->loc == b->loc && !strcmp(a->text, b->text);
}

/* a variable whose value is a whole word, so that no step in between narrows it */
int word_like (Fn *f, Opd *o) {
	int c;

	if (o->lit) return 0;
	c = classify(opd_type(f, o));
	return c == T_WORD || c == T_BPTR || c == T_WPTR;
}

/* is it "var op literal" (the literal may come first where the operation is commutative)? */
int const_form (Instr *in, Opd **var, uword *c) {
	Opd *a = &in->src[0], *b = &in->src[1];

	if (in->kind != K_BIN || in->dead) return 0;
	switch (in->op) {
	case BO_ADD: case BO_MUL: case BO_AND: case BO_OR: case BO_XOR:
		if (a->lit && !b->lit) {
			Opd *t = a;

			a = b;
			b = t;
		}
		break;
	case BO_SUB: case BO_OFFSET: case BO_SHL: case BO_SHR: case BO_SAR:
		break;
	default:
		return 0;
	}
	if (a->lit || !b->lit) return 0;
	*var = a;
	*c = b->val;
	return 1;
}

/* "x o1 c1" and then "o2 c2" as a single step */
int combine (int o1, uword c1, int o2, uword c2, int *op, uword *c) {
	uword d;

	if ((o1 == BO_ADD || o1 == BO_SUB) && (o2 == BO_ADD || o2 == BO_SUB)) {
		d = (o1 == BO_ADD ? c1 : 0u - c1) + (o2 == BO_ADD ? c2 : 0u - c2);
		if (!d) return FU_SAME;
		if ((sword)d < 0 && d != 0x80000000u) {		/* written as a Subtract, as a person would */
			*op = BO_SUB;
			*c = 0u - d;
		} else {
			*op = BO_ADD;
			*c = d;
		}
		return FU_OP;
	}
	if (o1 != o2) return FU_NO;
	*op = o1;
	switch (o1) {
	case BO_OFFSET:
		*c = c1 + c2;
		return *c ? FU_OP : FU_SAME;
	case BO_MUL:
		*c = c1 * c2;
		if (*c == 1) return FU_SAME;
		return FU_OP;			/* 0 is left for the next pass to see */
	case BO_AND:
		*c = c1 & c2;
		return *c == ONES ? FU_SAME : FU_OP;
	case BO_OR:
		*c = c1 | c2;
		return *c ? FU_OP : FU_SAME;
	case BO_XOR:
		*c = c1 ^ c2;
		return *c ? FU_OP : FU_SAME;
	case BO_SHL: case BO_SHR: case BO_SAR:
		if (c1 >= 32 || c2 >= 32) return FU_NO;	/* one of them faults */
		d = c1 + c2;
		if (!d) return FU_SAME;
		if (d < 32) {
			*c = d;
			return FU_OP;
		}
		if (o1 == BO_SAR) {			/* only the sign is left */
			*c = 31;
			return FU_OP;
		}
		*c = 0;				/* everything was shifted out */
		return FU_LIT;
	}
	return FU_NO;
}

/* can something be moved across q? mem: the variable may be seen by calls, faults or other threads */
int fuse_barrier (Instr *q, int mem) {
	switch (q->kind) {
	case K_LABEL: case K_GOTO: case K_BRANCH: case K_RETURN:
		return 1;
	case K_CALL: case K_LOAD: case K_STORE: case K_ALLOC:
		return mem;
	case K_BIN:
		return mem && (q->op == BO_DIV || q->op == BO_MOD);
	}
	return 0;
}

int touches (Instr *q, Opd *v, int write) {
	int k, n = write ? nwrites(q) : nreads(q);

	for (k = 0; k < n; k++)
		if (same_var(write ? wslot(q, k) : rslot(q, k), v)) return 1;
	return 0;
}

int pass_fuse (Fn *f) {
	int i, j, changed = 0, stale = 0;

	compact(f);
	count_refs(f);
	for (i = 1; i < f->n; i++) {
		Instr *in = f->v[i], *p = NULL;
		Opd *v, *x, vv, xx;
		uword c1, c2, c;
		int op, r, mem, readv = 0, ok = 1;

		if (in->vol || !const_form(in, &v, &c2) || !word_like(f, v)) continue;
		vv = *v;
		mem = vv.loc < 0;
		for (j = i - 1; j >= 0 && i - j <= FUSE_WINDOW; j--) {	/* what made v */
			Instr *q = f->v[j];

			if (q->dead || q->kind == K_DEFINE) continue;
			if (fuse_barrier(q, mem)) break;
			if (touches(q, &vv, 1)) {
				p = q;
				break;
			}
			if (touches(q, &vv, 0)) readv = 1;
		}
		if (!p || p->vol || nwrites(p) != 1 || !const_form(p, &x, &c1)) continue;
		if (!same_var(&p->dst, &vv)) continue;
		xx = *x;
		if (xx.loc < 0) mem = 1;
		/* x has to be what it was, and nothing may stop us from looking past what lies between */
		for (j++; j < i; j++) {
			Instr *q = f->v[j];

			if (q->dead || q->kind == K_DEFINE) continue;
			if (fuse_barrier(q, mem) || touches(q, &xx, 1)) {
				ok = 0;
				break;
			}
		}
		if (!ok) continue;
		r = combine(p->op, c1, in->op, c2, &op, &c);
		if (r == FU_NO) continue;

		if (same_var(&in->dst, &vv)) {		/* v is overwritten: the first step is not seen by anyone */
			if (readv) continue;
			p->dead = 1;
		} else {				/* v lives on: only worth it if the first step goes away */
			if (same_var(&xx, &vv)) continue;
			if (vv.loc < 0) continue;
			if (stale) {
				count_refs(f);
				stale = 0;
			}
			if (f->loc[vv.loc].reads != 1) continue;
		}
		if (r == FU_OP) {
			in->op = op;
			in->src[0] = xx;
			in->src[1] = mklit(c);
			in->dirty = 1;
		} else if (r == FU_SAME) {
			make_move(in, xx);
		} else {
			make_move(in, mklit(c));
		}
		stale = 1;
		changed++;
	}
	return changed;
}

int build_labels (Fn *f, Tab *lt) {
	int i;

	memset(lt, 0, sizeof *lt);
	for (i = 0; i < f->n; i++) {
		if (f->v[i]->kind != K_LABEL) continue;
		if (tab_get(lt, f->v[i]->name) >= 0) return 0;		/* twice: leave it */
		tab_put(lt, f->v[i]->name, i);
	}
	for (i = 0; i < f->n; i++)
		if ((f->v[i]->kind == K_GOTO || f->v[i]->kind == K_BRANCH) &&
			tab_get(lt, f->v[i]->label) < 0)
			return 0;					/* nowhere to go: leave it */
	return 1;
}

int is_jump (Instr *in) {
	return in->kind == K_GOTO || in->kind == K_BRANCH;
}

int pass_cfg (Fn *f) {
	Tab lt;
	int i, j, k, steps, changed = 0, n;
	int *tgt, *ref, *stack, sp = 0;
	char *reach;

	compact(f);
	n = f->n;
	if (!n || !build_labels(f, &lt)) return 0;
	tgt = xmalloc((unsigned long)n * sizeof *tgt);
	ref = xmalloc((unsigned long)n * sizeof *ref);
	stack = xmalloc((unsigned long)(n + 1) * sizeof *stack);
	reach = xmalloc((unsigned long)n);

	/* jump threading */
	for (i = 0; i < n; i++) {
		tgt[i] = -1;
		ref[i] = 0;
	}
	for (i = 0; i < n; i++) {
		if (f->v[i]->kind != K_LABEL) continue;
		for (j = i + 1; j < n && (f->v[j]->kind == K_LABEL || f->v[j]->kind == K_DEFINE); j++) ;
		if (j < n && f->v[j]->kind == K_GOTO && !f->v[j]->vol) tgt[i] = tab_get(&lt, f->v[j]->label);
	}
	for (i = 0; i < n; i++) {
		Instr *in = f->v[i];

		if (!is_jump(in) || in->vol) continue;
		k = tab_get(&lt, in->label);
		for (steps = 0; tgt[k] >= 0 && steps < n; steps++) k = tgt[k];
		if (steps >= n) continue;				/* goto-only cycle */
		if (strcmp(f->v[k]->name, in->label)) {
			in->label = f->v[k]->name;
			in->dirty = 1;
			changed++;
		}
	}

	/* jumps to the next instruction, and jumps over a jump */
	for (i = 0; i < n; i++) {
		Instr *in = f->v[i];

		if (in->dead || in->vol || !is_jump(in)) continue;
		for (j = i + 1; j < n; j++) {
			Instr *x = f->v[j];

			if (x->dead || x->kind == K_DEFINE) continue;
			if (x->kind != K_LABEL || !strcmp(x->name, in->label)) break;
		}
		if (j < n && f->v[j]->kind == K_LABEL && !strcmp(f->v[j]->name, in->label)) {
			in->dead = 1;
			changed++;
			continue;
		}
		if (in->kind != K_BRANCH) continue;
		for (j = i + 1; j < n && (f->v[j]->dead || f->v[j]->kind == K_DEFINE); j++) ;
		if (j >= n || f->v[j]->kind != K_GOTO || f->v[j]->vol) continue;
		for (k = j + 1; k < n; k++) {
			Instr *x = f->v[k];

			if (x->dead || x->kind == K_DEFINE) continue;
			if (x->kind != K_LABEL) break;
			if (!strcmp(x->name, in->label)) {
				in->op = cmpinv[in->op];
				in->label = f->v[j]->label;
				in->dirty = 1;
				f->v[j]->dead = 1;
				changed++;
				break;
			}
		}
	}

	/* unreachable code */
	memset(reach, 0, (unsigned long)n);
	stack[sp++] = 0;
	while (sp) {
		i = stack[--sp];
		while (i < n && !reach[i]) {
			Instr *in = f->v[i];

			reach[i] = 1;
			if (!in->dead) {
				if (in->kind == K_RETURN) break;
				if (is_jump(in)) stack[sp++] = tab_get(&lt, in->label);
				if (in->kind == K_GOTO) break;
			}
			i++;
		}
	}
	for (i = 0; i < n; i++) {
		if (reach[i] || f->v[i]->vol || f->v[i]->dead || f->v[i]->kind == K_DEFINE) continue;
		f->v[i]->dead = 1;
		changed++;
	}

	/* labels nobody uses */
	for (i = 0; i < n; i++)
		if (!f->v[i]->dead && is_jump(f->v[i])) ref[tab_get(&lt, f->v[i]->label)]++;
	for (i = 0; i < n; i++) {
		if (f->v[i]->dead || f->v[i]->kind != K_LABEL || ref[i]) continue;
		f->v[i]->dead = 1;
		changed++;
	}

	free(tgt);
	free(ref);
	free(stack);
	free(reach);
	compact(f);
	return changed;
}

/* is the jump at j the way back of a loop that can be unrolled? */
int find_loop (Fn *f, Tab *lt, int j, Loop *lp) {
	Instr *b = f->v[j];
	int i, k, t, cost = 0;

	if (!is_jump(b)) return 0;
	i = tab_get(lt, b->label);
	if (i < 0 || i >= j) return 0;				/* not a jump back */
	if (tab_get(&f->udone, b->label) >= 0) return 0;	/* done already */

	for (k = i + 1; k <= j; k++) {
		Instr *in = f->v[k];

		if (in->kind == K_DEFINE || in->kind == K_STRING) return 0;	/* not to be copied */
		if (in->kind != K_LABEL) cost++;
		if (k < j && is_jump(in)) {
			t = tab_get(lt, in->label);
			if (t >= i && t <= k) return 0;		/* an inner loop, or a second way back */
		}
	}
	if (cost > ucfg[unroll].body) return 0;

	lp->head = i;
	lp->back = j;
	lp->cost = cost;
	lp->trips = -1;
	lp->entries = 0;
	for (k = 0; k < f->n; k++) {
		if (!is_jump(f->v[k]) || (k >= i && k <= j)) continue;
		t = tab_get(lt, f->v[k]->label);
		if (t >= i && t <= j) lp->entries++;
	}

	lp->shape = LP_PLAIN;
	if (b->kind == K_BRANCH) {
		lp->shape = LP_BOTTOM;
	} else if (f->v[i + 1]->kind == K_BRANCH) {
		t = tab_get(lt, f->v[i + 1]->label);
		if (t < i || t > j) lp->shape = LP_TOP;		/* the first thing it does is leave */
	}
	return 1;
}

int entry_value (Fn *f, int head, int v, uword *val) {
	int i, k;

	for (i = head - 1; i >= 0; i--) {
		Instr *in = f->v[i];

		if (in->kind == K_LABEL || in->kind == K_GOTO || in->kind == K_RETURN) return 0;
		for (k = 0; k < nwrites(in); k++) {
			if (wslot(in, k)->loc != v) continue;
			if (in->kind != K_MOVE || !in->src[0].lit) return 0;
			*val = in->src[0].val;
			return 1;
		}
	}
	return 0;
}

long trip_count (Fn *f, Loop *lp) {
	Instr *t = f->v[lp->shape == LP_TOP ? lp->head + 1 : lp->back], *st;
	Opd *a = &t->src[0], *b = &t->src[1];
	int op = t->op, v, k, w, s = -1, nw = 0;
	uword cur, step, lim;
	const char *type;
	long n = 0;

	if (a->lit && !b->lit) {				/* 8 > i is i < 8 */
		Opd *x = a;

		a = b;
		b = x;
		op = cmpswap[op];
	}
	if (a->loc < 0 || !b->lit) return -1;
	v = a->loc;
	type = f->loc[v].type;
	if (classify(type) != T_WORD || uns_type(type)) return -1;	/* cmp_eval compares as signed */

	for (k = lp->head + 1; k < lp->back; k++)
		for (w = 0; w < nwrites(f->v[k]); w++)
			if (wslot(f->v[k], w)->loc == v) {
				nw++;
				s = k;
			}
	if (nw != 1) return -1;
	st = f->v[s];
	if (st->kind != K_BIN) return -1;
	if (st->op == BO_ADD && st->src[0].loc == v && st->src[1].lit) step = st->src[1].val;
	else if (st->op == BO_ADD && st->src[1].loc == v && st->src[0].lit) step = st->src[0].val;
	else if (st->op == BO_SUB && st->src[0].loc == v && st->src[1].lit) step = 0u - st->src[1].val;
	else return -1;
	if (!step) return -1;
	for (k = s + 1; k < lp->back; k++)			/* a way round the step */
		if (f->v[k]->kind == K_LABEL) return -1;
	if (!entry_value(f, lp->head, v, &cur)) return -1;

	lim = b->val;
	if (lp->shape == LP_TOP) {				/* tested before each pass */
		while (!cmp_eval(op, cur, lim)) {
			if (++n > UNROLL_SIM) return -1;
			cur += step;
		}
		return n;
	}
	do {							/* tested after the step */
		if (++n > UNROLL_SIM) return -1;
		cur += step;
	} while (cmp_eval(op, cur, lim));
	return n;
}

/* how to unroll, or -1 for not at all */
int unroll_mode (Loop *lp, int *copies) {
	const UnrollCfg *u = &ucfg[unroll];
	int k;

	if (lp->trips > 0 && lp->trips * lp->cost <= u->full) {
		*copies = (int)lp->trips;
		return UM_FULL;
	}
	if (lp->trips > 0)
		for (k = u->factor; k > 1; k--)
			if (lp->trips % k == 0) {
				*copies = k;
				return UM_DIV;
			}
	if (!u->check || lp->shape == LP_BOTTOM) return -1;
	*copies = u->factor;
	return UM_CHECK;
}

Instr *clone (Instr *x) {
	Instr *c = xmalloc(sizeof *c);

	*c = *x;
	if (x->args) {
		c->args = xmalloc((unsigned long)(x->nargs + 1) * sizeof *c->args);
		memcpy(c->args, x->args, (unsigned long)x->nargs * sizeof *c->args);
	}
	if (x->cdst) {
		c->cdst = xmalloc((unsigned long)(x->ncdst + 1) * sizeof *c->cdst);
		memcpy(c->cdst, x->cdst, (unsigned long)x->ncdst * sizeof *c->cdst);
	}
	return c;
}

char *fresh_label (Tab *lt) {
	static unsigned n;
	char *s;

	do s = xsprintf(".U%u", n++); while (tab_get(lt, s) >= 0);
	tab_put(lt, s, 0);
	return s;
}

void unroll_loop (Fn *f, Tab *lt, Loop *lp, int mode, int copies) {
	int i = lp->head, j = lp->back, k, m, q, n = 0, nl, cap;
	char *exitl = lp->shape == LP_TOP ? f->v[i + 1]->label : NULL;
	char **old, **nw;
	Instr **nv;

	cap = f->n + copies * (j - i) + 1;
	nv = xmalloc((unsigned long)cap * sizeof *nv);
	old = xmalloc((unsigned long)(j - i) * sizeof *old);
	nw = xmalloc((unsigned long)(j - i) * sizeof *nw);

	for (k = 0; k <= i; k++) nv[n++] = f->v[k];
	for (m = 0; m < copies; m++) {
		int notest = lp->shape == LP_TOP && (mode == UM_FULL || (mode == UM_DIV && m > 0));
		int noback = mode == UM_FULL || m < copies - 1;

		nl = 0;
		if (m)
			for (k = i + 1; k < j; k++)
				if (f->v[k]->kind == K_LABEL) {
					old[nl] = f->v[k]->name;
					nw[nl++] = fresh_label(lt);
				}
		for (k = i + 1; k <= j; k++) {
			Instr *c;

			if (k == j && noback) continue;		/* falls into the next copy */
			if (k == i + 1 && notest) continue;	/* cannot fire here */
			c = clone(f->v[k]);
			for (q = 0; q < nl; q++) {
				if (c->kind == K_LABEL && !strcmp(c->name, old[q])) {
					c->name = nw[q];
					c->dirty = 1;
				}
				if (is_jump(c) && !strcmp(c->label, old[q])) {
					c->label = nw[q];
					c->dirty = 1;
				}
			}
			nv[n++] = c;
		}
	}
	if (mode == UM_FULL) {
		f->v[i]->dead = 1;				/* nothing jumps to the head any more */
		if (exitl) {					/* the test that left now is a plain jump */
			Instr *g = newinstr(K_GOTO, "");

			g->label = exitl;
			g->dirty = 1;
			nv[n++] = g;
		}
	}
	for (k = j + 1; k < f->n; k++) nv[n++] = f->v[k];

	free(f->v);
	f->v = nv;
	f->n = n;
	f->cap = cap;
	free(old);
	free(nw);
}

int pass_unroll (Fn *f) {
	static const char *const how[] = { "fully", "by a divisor of the trips", "with exit tests" };
	Tab lt;
	int j, changed = 0;

	compact(f);
	if (!build_labels(f, &lt)) return 0;
	/* from the end, so that what is done never moves what is yet to be looked at */
	for (j = f->n - 1; j > 0; j--) {
		Loop lp;
		int mode, copies;

		if (!find_loop(f, &lt, j, &lp)) continue;
		if (lp.shape != LP_PLAIN && !lp.entries) lp.trips = trip_count(f, &lp);
		{
			int v;

			for (v = lp.head; v <= lp.back && !f->v[v]->vol; v++) ;
			if (v <= lp.back) continue;
		}
		if (lp.trips == 0) continue;			/* never runs */
		if ((mode = unroll_mode(&lp, &copies)) < 0) continue;
		if (unroll_max >= 0 && unrolled >= unroll_max) {
			static int said;

			if (stats && !said++)
				fprintf(stderr, "irop: %s: limit of %d unrolled loops reached, no more\n", f->name, unroll_max);
			return changed;
		}
		unrolled++;
		if (stats)
			fprintf(stderr, "irop: %s: unrolled loop %s %s, %d copies, %ld trips\n",
				f->name, f->v[lp.head]->name, how[mode], copies, lp.trips);
		tab_put(&f->udone, f->v[lp.head]->name, 1);
		unroll_loop(f, &lt, &lp, mode, copies);
		compact(f);
		changed++;
		if (!build_labels(f, &lt)) return changed;
		j = lp.head;
	}
	return changed;
}

/* the value of an operand, fetching a local's value on entry the first time */
int eval_read (Fn *f, int head, Opd *o, uword *val, char *known, uword *r) {
	if (o->lit) { *r = o->val; return 1; }
	if (o->loc < 0 || classify(f->loc[o->loc].type) != T_WORD) return 0;
	if (!known[o->loc]) {
		if (!entry_value(f, head, o->loc, &val[o->loc])) return 0;
		known[o->loc] = 1;
	}
	*r = val[o->loc];
	return 1;
}

int eval_uns (Fn *f, Instr *in) {
	int k;

	for (k = 0; k < 2; k++)
		if (in->src[k].loc >= 0 && uns_type(f->loc[in->src[k].loc].type)) return 1;
	return 0;
}

/* run from head until control leaves head .. back. returns the index reached,
 * or -1 if the loop can't be run */
int eval_run (Fn *f, Tab *lt, int head, int back, uword *val, char *known, char *set) {
	long steps = 0;
	int pc = head;

	while (pc >= head && pc <= back) {
		Instr *in = f->v[pc];
		uword a, b, r = 0;
		int taken;

		if (in->vol || ++steps > EVAL_STEPS || --eval_budget < 0) return -1;
		if (in->kind == K_LABEL || in->kind == K_DEFINE) { pc++; continue; }
		if (in->kind == K_GOTO || in->kind == K_BRANCH) {
			taken = 1;
			if (in->kind == K_BRANCH) {
				if (!eval_read(f, head, &in->src[0], val, known, &a) ||
				    !eval_read(f, head, &in->src[1], val, known, &b)) return -1;
				/* flipping the sign bits orders unsigned values */
				if (eval_uns(f, in)) { a ^= 0x80000000u; b ^= 0x80000000u; }
				taken = cmp_eval(in->op, a, b);
			}
			pc = taken ? tab_get(lt, in->label) : pc + 1;
			continue;
		}
		if (in->kind != K_MOVE && in->kind != K_BIN && in->kind != K_UN) return -1;
		if (in->dst.loc < 0 || classify(f->loc[in->dst.loc].type) != T_WORD) return -1;
		if (!eval_read(f, head, &in->src[0], val, known, &a)) return -1;
		if (in->kind == K_MOVE) {
			r = a;
		} else if (in->kind == K_UN) {
			r = in->op == UO_NEG ? 0u - a : ~a;
		} else {
			if (!eval_read(f, head, &in->src[1], val, known, &b)) return -1;
			if (in->op == BO_OFFSET) return -1;
			if ((in->op == BO_DIV || in->op == BO_MOD) && eval_uns(f, in)) {
				if (!b) return -1;
				r = in->op == BO_DIV ? a / b : a % b;
			} else if (!fold(in->op, a, b, &r)) {
				return -1;
			}
		}
		val[in->dst.loc] = r;
		known[in->dst.loc] = set[in->dst.loc] = 1;
		pc++;
	}
	return pc;
}

/* try the loop closed by the jump at back; 1 if it was replaced */
int eval_loop (Fn *f, Tab *lt, int head, int back) {
	uword *val;
	char *known, *set;
	Instr **old;
	unsigned long size = (unsigned long)f->nloc + 1;
	int i, t, end, n, done = 0;

	/* nothing may jump into it from outside */
	for (i = 0; i < f->n; i++) {
		if ((i >= head && i <= back) || !is_jump(f->v[i])) continue;
		t = tab_get(lt, f->v[i]->label);
		if (t >= head && t <= back) return 0;
	}

	val = xmalloc(size * sizeof *val);
	known = xmalloc(size);
	set = xmalloc(size);
	memset(known, 0, size);
	memset(set, 0, size);

	end = eval_run(f, lt, head, back, val, known, set);
	if (end >= 0) {
		n = f->n;
		old = xmalloc((unsigned long)n * sizeof *old);
		memcpy(old, f->v, (unsigned long)n * sizeof *old);
		f->n = 0;
		for (i = 0; i < head; i++) fn_push(f, old[i]);
		for (i = head; i <= back; i++)
			if (old[i]->kind == K_DEFINE) fn_push(f, old[i]);
		for (i = 0; i < f->nloc; i++) {
			Instr *m;

			if (!set[i]) continue;
			m = newinstr(K_MOVE, "");
			m->dst = mkopd(f, f->loc[i].name);
			make_move(m, mklit(val[i]));
			fn_push(f, m);
		}
		/* leave by the same way the loop did */
		if (end != back + 1) {
			Instr *g = newinstr(K_GOTO, "");

			g->label = old[end]->name;
			g->dirty = 1;
			fn_push(f, g);
		}
		for (i = back + 1; i < n; i++) fn_push(f, old[i]);
		free(old);
		done = 1;
	}
	free(val);
	free(known);
	free(set);
	return done;
}

int pass_eval (Fn *f) {
	Tab lt;
	int j, i;

	compact(f);
	if (!build_labels(f, &lt)) return 0;
	/* from the end, so that an outer loop is tried before the ones inside */
	for (j = f->n - 1; j >= 0; j--) {
		if (!is_jump(f->v[j])) continue;
		i = tab_get(&lt, f->v[j]->label);
		if (i >= 0 && i < j && eval_loop(f, &lt, i, j)) return 1;
	}
	return 0;
}

void add_const_global (const char *name) {
	kglob = xrealloc(kglob, (unsigned long)(nkglob + 1) * sizeof *kglob);
	kglob[nkglob++] = xstrdup(name);
}

static int stable (Opd *o) {
	int i;

	if (o->lit || o->loc >= 0) return 1;
	for (i = 0; i < nkglob; i++)
		if (!strcmp(kglob[i], o->text)) return 1;
	return 0;
}

int pass_reload (Fn *f) {
	Avail av[MAXAVAIL];
	char (*same)[96] = xmalloc((unsigned long)(f->nloc + 1) * sizeof *same);
	int n = 0, i, j, k, changed = 0;

#define FORGET() do { n = 0; for (j = 0; j < f->nloc; j++) same[j][0] = 0; } while (0)
#define CANON(o) ((o).loc >= 0 && same[(o).loc][0] ? same[(o).loc] : (o).text)
	FORGET();
	for (i = 0; i < f->n; i++) {
		Instr *in = f->v[i];
		Avail cur;
		int found = -1, record = 0;

		if (in->vol) {
			FORGET();
			continue;
		}
		if (in->dead || in->kind == K_DEFINE || in->kind == K_BRANCH) continue;
		if (in->kind != K_MOVE && in->kind != K_BIN && in->kind != K_UN &&
		    in->kind != K_CONVERT && in->kind != K_COMPARE && in->kind != K_LOAD) {
			FORGET();
			continue;
		}
		memset(&cur, 0, sizeof cur);
		cur.kind = in->kind;
		if ((in->kind == K_LOAD && stable(&in->src[0])) ||
		    (in->kind == K_BIN && (in->op == BO_ADD || in->op == BO_SUB || in->op == BO_OFFSET) &&
		     stable(&in->src[0]) && stable(&in->src[1]))) {
			snprintf(cur.a, sizeof cur.a, "%s", CANON(in->src[0]));
			if (in->kind == K_BIN) {
				cur.op = in->op;
				snprintf(cur.b, sizeof cur.b, "%s", CANON(in->src[1]));
			}
			record = in->dst.loc >= 0;
		}
		if (record)
			for (k = 0; k < n; k++)
				if (av[k].kind == cur.kind && av[k].op == cur.op &&
				    !strcmp(av[k].a, cur.a) && !strcmp(av[k].b, cur.b)) found = k;
		if (found >= 0) {	/* the same type, or it is not the same value */
			Opd e = mkopd(f, av[found].res);
			const char *t1 = opd_type(f, &e), *t2 = opd_type(f, &in->dst);

			if (!t1 || !t2 || strcmp(t1, t2)) found = -1;
		}

		/* the destination changes: drop what mentions its old value */
		for (k = j = 0; k < n; k++)
			if (strcmp(av[k].a, in->dst.text) && strcmp(av[k].b, in->dst.text) &&
			    strcmp(av[k].res, in->dst.text)) av[j++] = av[k];
		if (j != n && found >= 0) found = -1;	/* indices moved: skip */
		n = j;
		for (j = 0; j < f->nloc; j++)
			if (!strcmp(same[j], in->dst.text)) same[j][0] = 0;
		if (in->dst.loc >= 0) same[in->dst.loc][0] = 0;

		if (found >= 0) {
			if (strcmp(av[found].res, in->dst.text)) {
				snprintf(same[in->dst.loc], sizeof same[0], "%s", av[found].res);
				if (in->kind == K_LOAD) {
					in->kind = K_MOVE;
					in->src[0] = mkopd(f, av[found].res);
					in->dirty = 1;
					changed++;
				}
			}
		} else if (record && n < MAXAVAIL && strcmp(cur.a, in->dst.text) && strcmp(cur.b, in->dst.text)) {
			snprintf(cur.res, sizeof cur.res, "%s", in->dst.text);
			av[n++] = cur;
		}
	}
#undef FORGET
#undef CANON
	free(same);
	return changed;
}

/* the passes, until none of them has anything left to do */
void fn_passes (Fn *f) {
	int pass, c;

	for (pass = 0; pass < MAXPASSES; pass++) {
		c = pass_reload(f);
		c += pass_fwd(f);
		c += pass_coalesce(f);
		c += pass_fuse(f);
		c += pass_dce(f);
		c += pass_cfg(f);
		if (!c) break;
	}
}

void fn_optimize (Fn *f) {
	int round;

	fn_passes(f);
	while (unroll && pass_eval(f)) fn_passes(f);
	for (round = 0; unroll && round < UNROLL_ROUNDS; round++) {
		if (!pass_unroll(f)) break;
		fn_passes(f);
	}
	compact(f);
}

/* writing it back out; an instruction nobody touched is printed as it came */

void render_args (Buf *b, Opd *o, int n) {
	int i;

	for (i = 0; i < n; i++) {
		if (i) bputs(b, ", ");
		bputs(b, o[i].text);
	}
}

void render (Instr *in, Buf *b) {
	if (!in->dirty) {
		bprintf(b, "%s\n", in->orig);
		return;
	}
	switch (in->kind) {
	case K_LABEL:
		bprintf(b, "%s:\n", in->name);
		break;
	case K_DEFINE:
		bprintf(b, "\tDefine %s%s %s\n", in->isconst ? "Constant " : "", in->type, in->name);
		break;
	case K_MOVE:
		bprintf(b, "\tMove %s -> %s\n", in->src[0].text, in->dst.text);
		break;
	case K_BIN: {
		const char *l = in->src[0].text, *r = in->src[1].text;

		if (bo[in->op].shape == SH_FROM)
			bprintf(b, "\t%s %s From %s -> %s\n", bo[in->op].name, r, l, in->dst.text);
		else if (!strcmp(bo[in->op].kw, ","))
			bprintf(b, "\t%s %s, %s -> %s\n", bo[in->op].name, l, r, in->dst.text);
		else
			bprintf(b, "\t%s %s %s %s -> %s\n", bo[in->op].name, l, bo[in->op].kw, r, in->dst.text);
		break;
	}
	case K_UN:
		bprintf(b, "\t%s %s -> %s\n", in->op == UO_NEG ? "Negate" : "Not", in->src[0].text, in->dst.text);
		break;
	case K_CONVERT:
		bprintf(b, "\tConvert %s Into %s%s -> %s\n", in->src[0].text, in->type,
			in->aligned ? " Aligned" : "", in->dst.text);
		break;
	case K_COMPARE:
		bprintf(b, "\tCompare %s %s %s -> %s\n", in->src[0].text, cmpname[in->op],
			in->src[1].text, in->dst.text);
		break;
	case K_GOTO:
		bprintf(b, "\tGoto %s\n", in->label);
		break;
	case K_BRANCH:
		bprintf(b, "\tGoto %s If %s %s %s\n", in->label, in->src[0].text, cmpname[in->op],
			in->src[1].text);
		break;
	case K_LOAD:
		bprintf(b, "\tLoad %s -> %s\n", in->src[0].text, in->dst.text);
		break;
	case K_STORE:
		bprintf(b, "\tStore %s Into %s\n", in->src[0].text, in->src[1].text);
		break;
	case K_ALLOC:
		bprintf(b, "\tAllocate %s %s Aligned Word -> %s\n", in->type, in->src[0].text, in->dst.text);
		break;
	case K_STRING:
		bprintf(b, "\t%s -> %s\n", in->name, in->dst.text);
		break;
	case K_ADDR:
		bprintf(b, "\tAddress Function %s -> %s\n", in->name, in->dst.text);
		break;
	case K_CALL:
		if (in->indirect) {
			bprintf(b, "\tCall Pointer %s %s (", in->args[0].text, in->sig);
			render_args(b, in->args + 1, in->nargs - 1);
		} else {
			bprintf(b, "\tCall Function %s (", in->name);
			render_args(b, in->args, in->nargs);
		}
		bputs(b, ")");
		if (in->ncdst) {
			bputs(b, " -> ");
			render_args(b, in->cdst, in->ncdst);
		}
		bputc(b, '\n');
		break;
	case K_RETURN:
		bputs(b, "\tReturn (");
		if (in->nargs) render_args(b, in->args, in->nargs);
		else bputs(b, "None");
		bputs(b, ")\n");
		break;
	}
}

void fn_print (Fn *f, Buf *out) {
	int i;

	bprintf(out, "%s\n", f->head);
	for (i = 0; i < f->n; i++)
		if (!f->v[i]->dead) render(f->v[i], out);
	bprintf(out, "%s\n", f->tail);
}

/* instructions, not counting Defines and labels */
int fn_size (Fn *f) {
	int i, n = 0;

	for (i = 0; i < f->n; i++)
		if (!f->v[i]->dead && f->v[i]->kind != K_DEFINE && f->v[i]->kind != K_LABEL) n++;
	return n;
}

/* top level: variables are remembered for their types; functions are optimized */

void note_global (Toks *t) {
	int from, vol = take_volatile(t);

	if (t->n < 3 || (strcmp(t->v[0], "Define") && strcmp(t->v[0], "External"))) return;
	if (!strcmp(t->v[1], "Function")) return;
	if (vol) tab_put(&vtab, t->v[t->n - 1], 1);
	from = !strcmp(t->v[1], "Constant") ? 2 : 1;
	if (t->n - 1 - from < 1) return;
	if (ngtype == cgtype) {
		cgtype = cgtype ? cgtype * 2 : 32;
		gtype = xrealloc(gtype, (unsigned long)cgtype * sizeof *gtype);
	}
	tab_put(&gtab, t->v[t->n - 1], ngtype);
	gtype[ngtype++] = joinn(t, from, t->n - 1);
	if (from == 2) add_const_global(t->v[t->n - 1]);
}

int main (int argc, char **argv) {
	char *text, *p, **lines = NULL;
	int nlines = 0, clines = 0, i, j, before = 0, after = 0;
	Toks t = {0};
	Buf out = {0};

	for (i = 1; i < argc; i++) {
		if (!strcmp(argv[i], "-s")) {
			stats = 1;
		} else if (!strcmp(argv[i], "-u")) {
			unroll = UNROLL_DEFAULT;			/* a level may follow */
			if (i + 1 < argc && isdigit((unsigned char)argv[i + 1][0])) {
				unroll = atoi(argv[++i]);
				if (unroll > UNROLL_MAXLEVEL) fail("-u: level is 0 to %d", UNROLL_MAXLEVEL);
			}
		} else if (!strcmp(argv[i], "-m") && i + 1 < argc && isdigit((unsigned char)argv[i + 1][0])) {
			unroll_max = atoi(argv[++i]);
		} else {
			fprintf(stderr, "usage: %s [-s] [-u [level]] [-m loops] < file.ir > file.ir\n"
				"\t-u\tunroll loops; level 0 (off) to %d, %d if left out\n"
				"\t-m\tmost loops to unroll in all\n", argv[0], UNROLL_MAXLEVEL, UNROLL_DEFAULT);
			return 1;
		}
	}

	text = read_all(stdin);
	for (p = text; *p; ) {
		char *e = strchr(p, '\n');

		if (e) *e = 0;
		if (nlines == clines) {
			clines = clines ? clines * 2 : 256;
			lines = xrealloc(lines, (unsigned long)clines * sizeof *lines);
		}
		lines[nlines++] = p;
		if (!e) break;
		p = e + 1;
	}

	for (i = 0; i < nlines; ) {
		cur_line = (unsigned)i + 1;
		tokenize(lines[i], &t);
		if (t.n && (!strcmp(t.v[0], "Function") || (t.n == 1 && !strcmp(t.v[0], "Initialize")))) {
			Fn *f;

			for (j = i + 1; j < nlines; j++) {
				tokenize(lines[j], &t);
				if (t.n && !strcmp(t.v[0], "Finish")) break;
			}
			if (j == nlines) {			/* no end: not ours to fix */
				for (; i < nlines; i++) bprintf(&out, "%s\n", lines[i]);
				break;
			}
			f = fn_parse(lines + i, j - i + 1);
			if (f) {
				int b = fn_size(f), a;

				fn_optimize(f);
				a = fn_size(f);
				before += b;
				after += a;
				if (stats) fprintf(stderr, "irop: %s: %d -> %d\n", f->name, b, a);
				fn_print(f, &out);
			} else {
				for (; i <= j; i++) bprintf(&out, "%s\n", lines[i]);
			}
			i = j + 1;
			continue;
		}
		note_global(&t);
		bprintf(&out, "%s\n", lines[i]);
		i++;
	}
	if (stats) fprintf(stderr, "irop: total: %d -> %d instructions\n", before, after);
	if (out.s) fputs(out.s, stdout);
	return 0;
}
