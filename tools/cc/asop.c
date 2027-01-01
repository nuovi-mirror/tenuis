#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "helper.h"
#include "asop.h"

void die (const char *fmt, ...) {
	va_list ap;

	fprintf(stderr, "asop: ");
	va_start(ap, fmt);
	vfprintf(stderr, fmt, ap);
	va_end(ap);
	fputc('\n', stderr);
	exit(1);
}

int streq (const char *a, const char *b) {
	return a && b && !strcmp(a, b);
}

char *trim (char *s) {
	char *e;

	while (isspace((unsigned char)*s)) s++;
	e = s + strlen(s);
	while (e > s && isspace((unsigned char)e[-1])) *--e = 0;
	return s;
}

int valid_ident (const char *s) {
	if (!isalpha((unsigned char)*s) && *s != '_') return 0;
	for (; *s; s++)
		if (!isalnum((unsigned char)*s) && *s != '_') return 0;
	return 1;
}

/* registers are written rN; a bare number is not treated as one */
int isreg (const char *s) {
	char *e;
	long v;

	if (!s || (s[0] != 'r' && s[0] != 'R') || !isdigit((unsigned char)s[1])) return 0;
	v = strtol(s + 1, &e, 10);
	return !*e && v >= 0 && v <= 63;
}

int reg_eq (const char *a, const char *b) {
	return isreg(a) && isreg(b) && strtol(a + 1, NULL, 10) == strtol(b + 1, NULL, 10);
}

int numval (const char *s, long *v) {
	char *e;

	if (!s || !*s) return 0;
	errno = 0;
	*v = strtol(s, &e, 0);
	return !*e && !errno;
}

/* string -> pointer map (open addressing, no deletion) */

unsigned hash (const char *s) {
	unsigned h = 5381;

	while (*s) h = h * 33u + (unsigned char)*s++;
	return h;
}

void *map_get (Map *m, const char *k) {
	unsigned i;

	if (!m->cap) return NULL;
	for (i = hash(k) & (m->cap - 1); m->e[i].key; i = (i + 1) & (m->cap - 1))
		if (!strcmp(m->e[i].key, k)) return m->e[i].val;
	return NULL;
}

void map_put (Map *m, const char *k, void *v) {
	unsigned i;

	if ((m->n + 1) * 2 > m->cap) {
		Map nm = { NULL, m->cap ? m->cap * 2 : 64, 0 };
		unsigned j;

		nm.e = xmalloc(nm.cap * sizeof *nm.e);
		memset(nm.e, 0, nm.cap * sizeof *nm.e);
		for (j = 0; j < m->cap; j++)
			if (m->e[j].key) map_put(&nm, m->e[j].key, m->e[j].val);
		free(m->e);
		*m = nm;
	}
	for (i = hash(k) & (m->cap - 1); m->e[i].key; i = (i + 1) & (m->cap - 1))
		if (!strcmp(m->e[i].key, k)) { m->e[i].val = v; return; }
	m->e[i].key = xstrdup(k);
	m->e[i].val = v;
	m->n++;
}

void lv_add (LnVec *a, Ln *l) {
	if (a->n == a->cap) {
		a->cap = a->cap ? a->cap * 2 : 64;
		a->v = xrealloc(a->v, (unsigned long)a->cap * sizeof *a->v);
	}
	a->v[a->n++] = l;
}

Ln *new_ln (int kind, char *raw) {
	Ln *l = xmalloc(sizeof *l);

	memset(l, 0, sizeof *l);
	l->kind = kind;
	l->raw = raw;
	return l;
}

/* rebuild the text of an instruction from its parts */
void regen (Ln *l) {
	Buf b = {0};
	int i;

	bputc(&b, '\t');
	if (l->vol) bputs(&b, "volatile ");
	bputs(&b, l->op);
	for (i = 0; i < l->nargs; i++) {
		bputs(&b, i ? ", " : " ");
		bputs(&b, l->arg[i]);
	}
	if (l->cmt) {
		bputc(&b, '\t');
		bputs(&b, l->cmt);
	}
	l->raw = xstrdup(bstr(&b));
}

Ln *mk_insn (const char *op, const char *a0, const char *a1, const char *a2) {
	Ln *l = new_ln(K_INSN, NULL);

	l->op = xstrdup(op);
	if (a0) l->arg[l->nargs++] = xstrdup(a0);
	if (a1) l->arg[l->nargs++] = xstrdup(a1);
	if (a2) l->arg[l->nargs++] = xstrdup(a2);
	regen(l);
	return l;
}

Ln *mk_label (const char *name) {
	Ln *l = new_ln(K_LABEL, xsprintf("%s:", name));

	l->label = xstrdup(name);
	return l;
}

Ln *clone_insn (Ln *s, Map *ren) {
	Ln *l = xmalloc(sizeof *l);
	int i;

	*l = *s;
	for (i = 0; i < l->nargs; i++) {
		char *r = ren ? map_get(ren, s->arg[i]) : NULL;

		l->arg[i] = r ? r : s->arg[i];
	}
	regen(l);
	return l;
}

/* 1 = parsed, 0 = nothing on the line, -1 = not understood */
int lex (char *s, Lex *x) {
	char *p, *e, *start, *comment = NULL;
	int quoted = 0, esc = 0;

	memset(x, 0, sizeof *x);
	for (p = s; *p; p++) {
		if (esc) { esc = 0; continue; }
		if (quoted && *p == '\\') { esc = 1; continue; }
		if (*p == '"') { quoted = !quoted; continue; }
		if (!quoted && *p == ';') { comment = p; break; }
	}
	if (quoted) return -1;
	if (comment) {
		x->cmt = xstrdup(comment);
		*comment = 0;
	}
	p = trim(s);
	if (!*p) return 0;

	for (e = p; *e && !isspace((unsigned char)*e) && *e != ':'; e++) ;
	if (*e == ':') {
		*e = 0;
		if (!valid_ident(p)) return -1;
		x->label = p;
		p = trim(e + 1);
		if (!*p) return 1;
	}

	if (!strncmp(p, "volatile", 8) && isspace((unsigned char)p[8])) {
		x->vol = 1;
		p = trim(p + 8);
	}

	for (e = p; *e && !isspace((unsigned char)*e); e++) ;
	x->op = p;
	if (*e) *e++ = 0;
	for (p = x->op; *p; p++) *p = (char)tolower((unsigned char)*p);

	p = trim(e);
	if (!*p) return 1;

	quoted = esc = 0;
	start = p;
	for (;; p++) {
		if (esc) { esc = 0; continue; }
		if (quoted && *p == '\\') { esc = 1; continue; }
		if (*p == '"') { quoted = !quoted; continue; }
		if ((!quoted && *p == ',') || !*p) {
			char c = *p;

			if (x->nargs == MAXARGS) return -1;
			*p = 0;
			x->arg[x->nargs] = trim(start);
			if (!*x->arg[x->nargs]) return -1;
			x->nargs++;
			if (!c) break;
			start = p + 1;
		}
	}
	return 1;
}

int is_directive (const char *op) {
	return op[0] == '.' || !strcmp(op, "heap") || !strcmp(op, "entry") ||
	       !strcmp(op, "stack") || !strcmp(op, "multi") ||
	       !strcmp(op, "zeromove") || !strcmp(op, "zerokeep");
}

void set_args (Ln *l, Lex *x) {
	int i;

	l->op = xstrdup(x->op);
	l->nargs = x->nargs;
	for (i = 0; i < x->nargs; i++) l->arg[i] = xstrdup(x->arg[i]);
	l->cmt = x->cmt;
	l->vol = x->vol;
}

void parse_line (char *text, int *in_data) {
	char *copy = xstrdup(text);
	LnVec *sec = *in_data ? &data : &code;
	Lex x;
	Ln *l;
	int r = lex(copy, &x);

	if (r == 0) { lv_add(sec, new_ln(K_TEXT, xstrdup(text))); return; }
	if (r < 0) { lv_add(sec, new_ln(K_DIR, xstrdup(text))); return; }	/* keep it, never touch it */

	if (x.label && !x.op) {
		l = new_ln(K_LABEL, xstrdup(text));
		l->label = xstrdup(x.label);
		lv_add(sec, l);
		return;
	}
	if (!strcmp(x.op, ".data") && !*in_data) {
		l = new_ln(K_DIR, xstrdup(text));
		set_args(l, &x);
		if (x.label) { lv_add(&code, mk_label(x.label)); }
		lv_add(&data, l);
		*in_data = 1;
		return;
	}
	if (*in_data) {
		l = new_ln(!strcmp(x.op, ".word") ? K_DATA : K_DIR, xstrdup(text));
		set_args(l, &x);
		if (x.label) l->label = xstrdup(x.label);
		lv_add(sec, l);
		return;
	}
	if (x.label) lv_add(sec, mk_label(x.label));	/* label: insn  ->  two lines */
	l = new_ln(is_directive(x.op) ? K_DIR : K_INSN, NULL);
	set_args(l, &x);
	if (l->kind == K_DIR && !x.label) l->raw = xstrdup(text);
	else regen(l);
	lv_add(sec, l);
}

int is (Ln *l, const char *op, int nargs) {
	return l->kind == K_INSN && !l->vol && !strcmp(l->op, op) && l->nargs == nargs;
}

/* the instruction before/after line i, if only comments lie between */
int prev_ins (Ln **l, int i) {
	int j = i - 1;

	while (j >= 0 && l[j]->kind == K_TEXT) j--;
	return j >= 0 && l[j]->kind == K_INSN ? j : -1;
}

int next_ins (Ln **l, int n, int i) {
	int j = i + 1;

	while (j < n && l[j]->kind == K_TEXT) j++;
	return j < n && l[j]->kind == K_INSN ? j : -1;
}

int push_opnd (Ln *l, Opnd *o) {
	if (l->kind != K_INSN || l->vol || l->nargs != 1) return 0;
	if (!strcmp(l->op, "pushl")) o->kind = 'l';
	else if (!strcmp(l->op, "pushh")) o->kind = 'h';
	else if (!strcmp(l->op, "pushr") && isreg(l->arg[0])) o->kind = 'r';
	else return 0;
	o->text = l->arg[0];
	return 1;
}

int pop_opnd (Ln *l, Opnd *o) {
	if (l->kind != K_INSN || l->vol || l->nargs != 1) return 0;
	if (!strcmp(l->op, "poph")) o->kind = 'h';
	else if (!strcmp(l->op, "popr") && isreg(l->arg[0])) o->kind = 'r';
	else return 0;
	o->text = l->arg[0];
	return 1;
}

int same_loc (Opnd *a, Opnd *b) {
	if (a->kind != b->kind) return 0;
	if (a->kind == 'r') return reg_eq(a->text, b->text);
	if (a->kind == 'h') return streq(a->text, b->text);
	return 0;
}

/* moves happen one after the other, so no destination may be read later on */
int moves_ok (Opnd *src, Opnd *dst, int n) {
	int i, j;

	for (i = 0; i < n; i++)
		for (j = i + 1; j < n; j++)
			if (same_loc(&dst[i], &src[j])) return 0;
	return 1;
}

void emit_moves (LnVec *out, Opnd *src, Opnd *dst, int n) {
	int k;

	for (k = 0; k < n; k++) {
		char op[16];

		if (same_loc(&src[k], &dst[k])) continue;
		snprintf(op, sizeof op, "load%c%c", src[k].kind, dst[k].kind);
		lv_add(out, mk_insn(op, src[k].text, dst[k].text, NULL));
	}
}

int match_call (Ln **l, int n, int jmp, Site *s, int full) {
	int p, c, q, k;
	long a, count;

	memset(s, 0, sizeof *s);
	if (!is(l[jmp], "jmpl", 1)) return 0;
	s->callee = l[jmp]->arg[0];
	s->jmp = jmp;
	p = prev_ins(l, jmp);
	if (p < 0 || !is(l[p], "pushl", 1)) return 0;
	s->ret = l[p]->arg[0];
	if (!valid_ident(s->ret)) return 0;

	for (k = jmp + 1; k < n && (l[k]->kind == K_TEXT || l[k]->kind == K_LABEL); k++) {
		if (l[k]->kind != K_LABEL) continue;
		if (s->nlab == MAXLAB) return 0;
		s->lab[s->nlab++] = k;
	}
	for (a = 0; a < s->nlab && !streq(l[s->lab[a]]->label, s->ret); a++) ;
	if (a == s->nlab) return 0;
	if (!full) return 1;

	c = prev_ins(l, p);
	if (c < 0 || !is(l[c], "pushl", 1) || !numval(l[c]->arg[0], &count)) return 0;
	if (count < 0 || count > MAXP) return 0;
	for (q = c, a = 0; a < count; a++) {
		q = prev_ins(l, q);
		if (q < 0 || !push_opnd(l[q], &s->arg[a])) return 0;
	}
	s->nargs = (int)count;
	s->first = count ? q : c;

	if (k >= n || !is(l[k], "popr", 1) || !isreg(l[k]->arg[0])) return 0;
	s->popr = k;
	s->cnt = l[k]->arg[0];
	return 1;
}

int get_consumers (Ln **l, int n, Site *s, int nvals, Opnd *dst, int *discard) {
	int last = s->popr, j, k;

	j = next_ins(l, n, last);
	if (j >= 0 && is(l[j], "subrrr", 3) && reg_eq(l[j]->arg[0], "r63") &&
	    reg_eq(l[j]->arg[1], s->cnt) && reg_eq(l[j]->arg[2], "r63")) {
		*discard = 1;
		return j;
	}
	*discard = 0;
	for (k = 0; k < nvals; k++) {
		j = next_ins(l, n, last);
		if (j < 0 || !pop_opnd(l[j], &dst[k])) return -1;
		last = j;
	}
	return last;
}

int count_insns (Unit *u) {
	int i, c = 0;

	for (i = 0; i < u->L.n; i++) c += u->L.v[i]->kind == K_INSN;
	return c;
}

/* Split the code at the labels that are called (and at the entry point). */
void split_units (void) {
	Map codelab = {0}, bnd = {0}, retlab = {0};
	int i, nb = 0, *bi = NULL, *start;
	Site s;

	for (i = 0; i < code.n; i++)
		if (code.v[i]->kind == K_LABEL) map_put(&codelab, code.v[i]->label, MAPINT(1));
	for (i = 0; i < code.n; i++)
		if (match_call(code.v, code.n, i, &s, 0) && map_get(&codelab, s.callee))
			map_put(&bnd, s.callee, MAPINT(1));
	for (i = 0; i < code.n; i++)
		if (code.v[i]->kind == K_DIR && !strcmp(code.v[i]->op, "entry") && code.v[i]->nargs == 1 &&
		    map_get(&codelab, code.v[i]->arg[0]))
			map_put(&bnd, code.v[i]->arg[0], MAPINT(1));

	for (i = 0; i < code.n; i++)
		if (match_call(code.v, code.n, i, &s, 0)) map_put(&retlab, s.ret, MAPINT(1));
	for (i = 0; i < code.n; i++) {
		int j = i, a, b;

		if (code.v[i]->kind != K_LABEL || map_get(&bnd, code.v[i]->label) ||
		    map_get(&retlab, code.v[i]->label)) continue;
		while (j < code.n && (code.v[j]->kind == K_LABEL || code.v[j]->kind == K_TEXT)) j++;
		if (j >= code.n) continue;
		a = j < code.n && code.v[j]->kind == K_INSN ? j : -1;
		b = a >= 0 ? next_ins(code.v, code.n, a) : -1;
		if (a >= 0 && b >= 0 && (is(code.v[a], "poph", 1) || is(code.v[a], "popr", 1)) &&
		    is(code.v[b], "popr", 1))
			map_put(&bnd, code.v[i]->label, MAPINT(1));
	}

	bi = xmalloc((unsigned long)(code.n + 1) * sizeof *bi);
	for (i = 0; i < code.n; i++)
		if (code.v[i]->kind == K_LABEL && map_get(&bnd, code.v[i]->label)) bi[nb++] = i;

	units = xmalloc((unsigned long)(nb + 1) * sizeof *units);
	memset(units, 0, (unsigned long)(nb + 1) * sizeof *units);
	start = xmalloc((unsigned long)(nb + 2) * sizeof *start);
	start[0] = 0;
	for (i = 0; i < nb; i++) {
		int s0 = bi[i];

		while (s0 > start[i] && code.v[s0 - 1]->kind == K_TEXT) s0--;	/* its leading comments */
		start[i + 1] = s0;
	}
	start[nb + 1] = code.n;
	/* units[0] is the head; units[i + 1] starts at start[i + 1] */
	nunits = nb + 1;
	for (i = 0; i < nunits; i++) {
		int a = start[i], b = i + 1 < nunits ? start[i + 1] : code.n, j;

		if (i) units[i].name = code.v[bi[i - 1]]->label;
		for (j = a; j < b; j++) lv_add(&units[i].L, code.v[j]);
	}
}

const char *analyze (Unit *u) {
	Func *f = &u->f;
	Ln **l = u->L.v;
	int n = u->L.n, i, j, k;
	char *mark;
	Map internal = {0};
	Site s;

	memset(f, 0, sizeof *f);
	mark = xmalloc((unsigned long)n + 1);
	memset(mark, 0, (unsigned long)n + 1);
	f->size = count_insns(u);

	if (!u->name) NO("not a function");
	for (i = 0; i < n && l[i]->kind == K_TEXT; i++) ;
	if (i >= n || l[i]->kind != K_LABEL || !streq(l[i]->label, u->name)) NO("no entry label");

	/* prologue: return address, argument count, parameters */
	j = next_ins(l, n, i);
	if (j < 0) NO("no prologue");
	if (is(l[j], "poph", 1)) { f->ra_kind = 'h'; f->ra = l[j]->arg[0]; }
	else if (is(l[j], "popr", 1) && isreg(l[j]->arg[0])) { f->ra_kind = 'r'; f->ra = l[j]->arg[0]; }
	else NO("no prologue");
	k = next_ins(l, n, j);
	if (k < 0 || !is(l[k], "popr", 1) || !isreg(l[k]->arg[0])) NO("no prologue");
	f->cnt = l[k]->arg[0];
	for (;;) {
		Opnd o;

		j = next_ins(l, n, k);
		if (j < 0 || !pop_opnd(l[j], &o)) break;
		if (f->nparams == MAXP) NO("too many parameters");
		f->param[f->nparams++] = o;
		k = j;
	}
	f->body = k + 1;

	for (i = f->body; i < n; i++)
		if (l[i]->kind == K_LABEL) map_put(&internal, l[i]->label, MAPINT(1));

	/* returns */
	f->ret = xmalloc((unsigned long)(n + 1) * sizeof *f->ret);
	for (i = f->body; i < n; i++) {
		Ret *r = &f->ret[f->nret];
		int q, a;
		long count;

		if (l[i]->kind == K_DIR || l[i]->kind == K_DATA) NO("directive inside");
		if (!is(l[i], "jmpr", 1)) continue;
		q = prev_ins(l, i);
		if (f->ra_kind == 'h') {
			if (q < 0 || !is(l[q], "loadhr", 2) || !streq(l[q]->arg[0], f->ra) ||
			    !reg_eq(l[q]->arg[1], l[i]->arg[0])) NO("unknown jmpr");
			r->load = q;
			q = prev_ins(l, q);
		} else {
			if (!reg_eq(l[i]->arg[0], f->ra)) NO("unknown jmpr");
			r->load = -1;
		}
		if (q < 0 || !is(l[q], "pushl", 1) || !numval(l[q]->arg[0], &count) ||
		    count < 0 || count > MAXRET) NO("unknown return");
		r->cnt = q;
		r->n = (int)count;
		for (a = 0; a < count; a++) {
			q = prev_ins(l, q);
			if (q < 0 || !push_opnd(l[q], &r->v[a])) NO("unknown return");
		}
		r->start = count ? q : r->cnt;
		r->end = i;
		mark[r->cnt] = 1;
		if (r->load >= 0) mark[r->load] = 1;
		mark[i] = 1;
		f->nret++;
	}
	if (!f->nret) NO("never returns");
	f->nvals = f->ret[0].n;
	for (i = 1; i < f->nret; i++)
		if (f->ret[i].n != f->nvals) NO("returns differ in count");

	/* calls inside: their pushl RET and jmpl may name things outside */
	for (i = f->body; i < n; i++) {
		if (!is(l[i], "jmpl", 1) || !match_call(l, n, i, &s, 0)) continue;
		mark[i] = 3;
		mark[prev_ins(l, i)] = 3;
	}

	for (i = f->body; i < n; i++) {
		int a;

		if (l[i]->kind != K_INSN || mark[i] == 1) continue;
		if (!strncmp(l[i]->op, "spawn", 5) || !strcmp(l[i]->op, "jmpr") ||
		    !strcmp(l[i]->op, "jmph") || !strcmp(l[i]->op, "retr") ||
		    (!strncmp(l[i]->op, "fcall", 5) && isdigit((unsigned char)l[i]->op[5]))) NO("spawns or jumps");
		for (a = 0; a < l[i]->nargs; a++) {
			char *t = l[i]->arg[a];

			if (streq(t, u->name)) NO("refers to itself");
			if (f->ra_kind == 'h' && streq(t, f->ra)) NO("uses its return address");
			if (f->ra_kind == 'r' && reg_eq(t, f->ra)) NO("uses its return address");
			if (mark[i] != 3 && map_get(&codelabels, t) && !map_get(&internal, t)) NO("jumps outside");
		}
	}

	/* nothing else may refer to a label inside it */
	for (j = 0; j < nunits; j++) {
		if (&units[j] == u) continue;
		for (i = 0; i < units[j].L.n; i++) {
			Ln *x = units[j].L.v[i];
			int a;

			if (x->kind != K_INSN && x->kind != K_DIR) continue;
			for (a = 0; a < x->nargs; a++)
				if (map_get(&internal, x->arg[a])) NO("label used from outside");
		}
	}
	for (i = 0; i < data.n; i++)
		for (k = 0; k < data.v[i]->nargs; k++)
			if (map_get(&internal, data.v[i]->arg[k])) NO("label used from outside");

	free(mark);
	f->ok = 1;
	f->why = "ok";
	return NULL;
}

void add_edge (int from, int to) {
	int i;

	for (i = 0; i < nadj[from]; i++)
		if (adj[from][i] == to) return;
	adj[from] = xrealloc(adj[from], (unsigned long)(nadj[from] + 1) * sizeof **adj);
	adj[from][nadj[from]++] = to;
}

void tarjan (int v) {
	int i;

	tidx[v] = tlow[v] = ++tcount;
	tstk[tsp++] = v;
	ton[v] = 1;
	for (i = 0; i < nadj[v]; i++) {
		int w = adj[v][i];

		if (!tidx[w]) {
			tarjan(w);
			if (tlow[w] < tlow[v]) tlow[v] = tlow[w];
		} else if (ton[w] && tidx[w] < tlow[v]) {
			tlow[v] = tidx[w];
		}
	}
	if (tlow[v] == tidx[v]) {
		int top = tsp, w, self = 0;

		do { w = tstk[--top]; } while (w != v);
		for (i = 0; i < nadj[v]; i++) if (adj[v][i] == v) self = 1;
		for (i = top; i < tsp; i++) {
			w = tstk[i];
			ton[w] = 0;
			if (tsp - top > 1 || self) units[w].recursive = 1;
			order[norder++] = w;	/* callees come out before their callers */
		}
		tsp = top;
	}
}

void build_graph (void) {
	int i, j;
	Site s;

	memset(&unit_of, 0, sizeof unit_of);
	for (i = 0; i < nunits; i++)
		if (units[i].name) map_put(&unit_of, units[i].name, MAPINT(i + 1));
	adj = xmalloc((unsigned long)nunits * sizeof *adj);
	nadj = xmalloc((unsigned long)nunits * sizeof *nadj);
	memset(adj, 0, (unsigned long)nunits * sizeof *adj);
	memset(nadj, 0, (unsigned long)nunits * sizeof *nadj);
	for (i = 0; i < nunits; i++)
		for (j = 0; j < units[i].L.n; j++)
			if (match_call(units[i].L.v, units[i].L.n, j, &s, 0)) {
				int t = INTMAP(map_get(&unit_of, s.callee));

				if (t) add_edge(i, t - 1);
			}
	tidx = xmalloc((unsigned long)nunits * sizeof *tidx);
	tlow = xmalloc((unsigned long)nunits * sizeof *tlow);
	ton = xmalloc((unsigned long)nunits * sizeof *ton);
	tstk = xmalloc((unsigned long)nunits * sizeof *tstk);
	order = xmalloc((unsigned long)nunits * sizeof *order);
	memset(tidx, 0, (unsigned long)nunits * sizeof *tidx);
	memset(ton, 0, (unsigned long)nunits * sizeof *ton);
	tsp = tcount = norder = 0;
	for (i = 0; i < nunits; i++) if (!tidx[i]) tarjan(i);
}

int is_final (Unit *g, Ret *r) {
	Ln **l = g->L.v;
	int n = g->L.n, j = r->end + 1;

	while (j < n && l[j]->kind == K_TEXT) j++;
	if (j < n && is(l[j], "halt", 0)) j++;		/* dead, after a return */
	while (j < n && l[j]->kind == K_TEXT) j++;
	return j >= n;
}

/* returns 1 and the line to carry on from if the call was inlined */
int do_inline (Unit *u, Site *s, Unit *g, int *resume) {
	Func *f = &g->f;
	Ln **gl = g->L.v;
	Opnd dst[MAXRET];
	LnVec out = {0};
	Map ren = {0};
	int discard, last, i, k, tries;
	char suf[24];

	if (s->nargs != f->nparams) return 0;
	last = get_consumers(u->L.v, u->L.n, s, f->nvals, dst, &discard);
	if (last < 0) return 0;
	if (!moves_ok(s->arg, f->param, f->nparams)) return 0;
	if (!discard)
		for (i = 0; i < f->nret; i++)
			if (!moves_ok(f->ret[i].v, dst, f->nvals)) return 0;

	/* give the copy's own labels fresh names */
	for (tries = 0; tries < 16; tries++) {
		int clash = 0;

		memset(&ren, 0, sizeof ren);
		snprintf(suf, sizeof suf, "_i%d", ++inl_ctr);
		for (i = f->body; i < g->L.n; i++) {
			char *nm;

			if (gl[i]->kind != K_LABEL) continue;
			if (strlen(gl[i]->label) + strlen(suf) >= MAX_LABEL_LEN) return 0;
			nm = xsprintf("%s%s", gl[i]->label, suf);
			if (map_get(&allnames, nm)) clash = 1;
			map_put(&ren, gl[i]->label, nm);
		}
		if (!clash) break;
	}
	if (tries == 16) return 0;

	for (i = 0; i < s->first; i++) lv_add(&out, u->L.v[i]);
	lv_add(&out, new_ln(K_TEXT, xsprintf("\t; inlined %s", g->name)));
	emit_moves(&out, s->arg, f->param, f->nparams);

	/* the prologue's popr is gone, but a variadic body reads the argument count
	   (to size its '...'), so put the caller's count where the popr would have */
	{
		char num[24];
		int clobbered = 0;

		for (i = 0; i < f->nparams; i++)
			if (f->param[i].kind == 'r' && reg_eq(f->param[i].text, f->cnt)) clobbered = 1;
		if (!clobbered) {
			snprintf(num, sizeof num, "%d", s->nargs);
			lv_add(&out, mk_insn("loadlr", num, f->cnt, NULL));
		}
	}

	{
		int after_ret = 0;

		for (i = f->body; i < g->L.n; ) {
			Ln *ln = gl[i];
			Ret *r = NULL;

			for (k = 0; k < f->nret; k++)
				if (f->ret[k].start == i) r = &f->ret[k];
			if (r) {
				if (!discard) emit_moves(&out, r->v, dst, f->nvals);
				if (!is_final(g, r)) lv_add(&out, mk_insn("jmpl", s->ret, NULL, NULL));
				i = r->end + 1;
				after_ret = 1;
				continue;
			}
			if (ln->kind == K_TEXT) {
				lv_add(&out, ln);
			} else if (ln->kind == K_LABEL) {
				lv_add(&out, mk_label(map_get(&ren, ln->label)));
				after_ret = 0;
			} else {
				if (!(after_ret && is(ln, "halt", 0))) lv_add(&out, clone_insn(ln, &ren));
				after_ret = 0;
			}
			i++;
		}
	}
	*resume = out.n;
	for (k = 0; k < s->nlab; k++) lv_add(&out, u->L.v[s->lab[k]]);	/* RET: and friends */
	for (i = last + 1; i < u->L.n; i++) lv_add(&out, u->L.v[i]);

	for (i = 0; i < (int)ren.cap; i++)
		if (ren.e[i].key) {
			map_put(&allnames, ren.e[i].val, MAPINT(1));
			map_put(&gen_labels, ren.e[i].val, MAPINT(1));
		}
	u->L = out;
	st.inlined++;
	return 1;
}

void inline_into (Unit *u) {
	int i;
	Site s;

	for (i = 0; i < u->L.n; i++) {
		Unit *g;
		int t, once, resume;

		if (!match_call(u->L.v, u->L.n, i, &s, 1)) continue;
		t = INTMAP(map_get(&unit_of, s.callee));
		if (!t) continue;
		g = &units[t - 1];
		if (g == u || g->recursive || !g->analyzed || !g->f.ok) {
			if (verbose && g != u && g->analyzed)
				fprintf(stderr, "asopt: not inlining %s into %s: %s\n", g->name, u->name ? u->name : "<head>",
				    g->recursive ? "recursive" : g->f.why);
			continue;
		}
		once = INTMAP(map_get(&ncalls, s.callee)) == 1 &&
		       INTMAP(map_get(&nmentions, s.callee)) == 1;
		if (!once && g->f.size > inline_n) continue;
		if (do_inline(u, &s, g, &resume)) {
			if (verbose)
				fprintf(stderr, "asopt: inlined %s into %s (%d instructions%s)\n", g->name,
				    u->name ? u->name : "<head>", g->f.size, once ? ", only call" : "");
			i = resume - 1;
		} else if (verbose) {
			fprintf(stderr, "asopt: could not inline %s into %s: call or return does not fit\n",
			    g->name, u->name ? u->name : "<head>");
		}
	}
}

void count_mentions (Map *m) {
	Map labs = {0};
	int i, j, a;

	for (i = 0; i < nunits; i++)
		for (j = 0; j < units[i].L.n; j++)
			if (units[i].L.v[j]->kind == K_LABEL) map_put(&labs, units[i].L.v[j]->label, MAPINT(1));
	for (i = 0; i < data.n; i++)
		if (data.v[i]->label) map_put(&labs, data.v[i]->label, MAPINT(1));
	for (i = 0; i < nunits; i++)
		for (j = 0; j < units[i].L.n; j++) {
			Ln *x = units[i].L.v[j];

			if (x->kind != K_INSN && x->kind != K_DIR) continue;
			for (a = 0; a < x->nargs; a++)
				if (map_get(&labs, x->arg[a]))
					map_put(m, x->arg[a], MAPINT(INTMAP(map_get(m, x->arg[a])) + 1));
		}
	for (i = 0; i < data.n; i++) {
		Ln *x = data.v[i];

		if (x->dead || (x->kind != K_DATA && x->kind != K_DIR)) continue;
		for (a = 0; a < x->nargs; a++)
			if (map_get(&labs, x->arg[a]))
				map_put(m, x->arg[a], MAPINT(INTMAP(map_get(m, x->arg[a])) + 1));
	}
}

int ends_in_jump (Unit *u) {
	int i;

	for (i = u->L.n - 1; i >= 0; i--) {
		Ln *x = u->L.v[i];

		if (x->kind != K_INSN) continue;
		return !strcmp(x->op, "halt") || !strcmp(x->op, "jmpl") || !strcmp(x->op, "jmpr") ||
			!strcmp(x->op, "jmph") ||
			!strcmp(x->op, "retr");
	}
	return 0;
}

void dce (void) {
	Map node = {0};
	Block *blk;
	int nblk = 0, i, j, a, total, *wl, nwl = 0, root = -1, changed;
	char *live, *removed;

	/* data blocks: a labelled line, the lines under it, and the comments above it */
	blk = xmalloc((unsigned long)(data.n + 1) * sizeof *blk);
	for (i = 0; i < data.n; i++) {
		if (!data.v[i]->label) continue;
		j = i;
		while (j > 0 && data.v[j - 1]->kind == K_TEXT && (nblk == 0 || j - 1 >= blk[nblk - 1].start + 1)) j--;
		if (nblk) blk[nblk - 1].end = j;
		blk[nblk].start = j;
		blk[nblk].end = data.n;
		nblk++;
	}
	total = nunits + nblk;
	live = xmalloc((unsigned long)total + 1);
	removed = xmalloc((unsigned long)total + 1);
	memset(live, 0, (unsigned long)total + 1);
	memset(removed, 0, (unsigned long)total + 1);
	wl = xmalloc((unsigned long)(total + 1) * sizeof *wl);

	for (i = 0; i < nunits; i++)
		for (j = 0; j < units[i].L.n; j++)
			if (units[i].L.v[j]->kind == K_LABEL) map_put(&node, units[i].L.v[j]->label, MAPINT(i + 1));
	for (i = 0; i < nblk; i++)
		for (j = blk[i].start; j < blk[i].end; j++)
			if (data.v[j]->label) map_put(&node, data.v[j]->label, MAPINT(nunits + i + 1));

	MARK(0);					/* the head is always kept */
	for (i = 0; i < nunits && root < 0; i++)
		for (j = 0; j < units[i].L.n; j++)
			if (units[i].L.v[j]->kind == K_DIR && !strcmp(units[i].L.v[j]->op, "entry") &&
			    units[i].L.v[j]->nargs == 1) {
				int t = INTMAP(map_get(&node, units[i].L.v[j]->arg[0]));

				if (t) root = t - 1;
			}
	if (root < 0)					/* no entry directive: it starts at the first instruction */
		for (i = 0; i < nunits && root < 0; i++)
			for (j = 0; j < units[i].L.n; j++)
				if (units[i].L.v[j]->kind == K_INSN) { root = i; break; }
	if (root >= 0) MARK(root);

	while (nwl) {
		int v = wl[--nwl];

		if (v < nunits) {
			for (i = 0; i < units[v].L.n; i++) {
				Ln *x = units[v].L.v[i];

				if (x->kind != K_INSN && x->kind != K_DIR) continue;
				for (a = 0; a < x->nargs; a++) {
					int t = INTMAP(map_get(&node, x->arg[a]));

					if (t) MARK(t - 1);
				}
			}
			if (v + 1 < nunits && !ends_in_jump(&units[v])) MARK(v + 1);
		} else {
			for (i = blk[v - nunits].start; i < blk[v - nunits].end; i++)
				for (a = 0; a < data.v[i]->nargs; a++) {
					int t = INTMAP(map_get(&node, data.v[i]->arg[a]));

					if (t) MARK(t - 1);
				}
		}
	}
	if (root < 0) return;				/* nothing to go on, leave it all */

	for (i = 0; i < nunits; i++) removed[i] = !live[i];

	/* a data block goes if it is dead and only removed things refer to it */
	do {
		changed = 0;
		for (i = 0; i < total; i++) {
			if (!removed[i]) continue;
			if (i < nunits) {
				for (j = 0; j < units[i].L.n; j++) {
					Ln *x = units[i].L.v[j];

					if (x->kind != K_INSN && x->kind != K_DIR) continue;
					for (a = 0; a < x->nargs; a++) {
						int t = INTMAP(map_get(&node, x->arg[a]));

						if (t > nunits && !live[t - 1] && !removed[t - 1]) { removed[t - 1] = 1; changed = 1; }
					}
				}
			} else {
				for (j = blk[i - nunits].start; j < blk[i - nunits].end; j++)
					for (a = 0; a < data.v[j]->nargs; a++) {
						int t = INTMAP(map_get(&node, data.v[j]->arg[a]));

						if (t > nunits && !live[t - 1] && !removed[t - 1]) { removed[t - 1] = 1; changed = 1; }
					}
			}
		}
	} while (changed);

	for (i = 0; i < nunits; i++) {
		LnVec keep = {0};

		if (!removed[i] || units[i].gone) continue;
		units[i].gone = 1;
		for (j = 0; j < units[i].L.n; j++) {
			if (units[i].L.v[j]->kind == K_DIR) lv_add(&keep, units[i].L.v[j]);	/* never drop a directive */
			else st.removed_insns += units[i].L.v[j]->kind == K_INSN;
		}
		if (verbose) fprintf(stderr, "asopt: removed %s\n", units[i].name ? units[i].name : "<head>");
		units[i].L = keep;
		st.removed_units++;
	}
	for (i = 0; i < nblk; i++) {
		if (!removed[nunits + i]) continue;
		for (j = blk[i].start; j < blk[i].end; j++) data.v[j]->dead = 1;
		st.removed_data++;
	}
}

void drop_orphans (Map *orig) {
	Map now = {0};
	int i, j;

	count_mentions(&now);
	for (i = 0; i < nunits; i++) {
		LnVec keep = {0};

		for (j = 0; j < units[i].L.n; j++) {
			Ln *x = units[i].L.v[j];

			if (x->kind == K_LABEL && !INTMAP(map_get(&now, x->label)) &&
			    (INTMAP(map_get(orig, x->label)) || map_get(&gen_labels, x->label))) {
				st.dropped_labels++;
				continue;
			}
			lv_add(&keep, x);
		}
		units[i].L = keep;
	}
}

int count_labels (void) {
	int i, j, n = 0;

	for (i = 0; i < nunits; i++)
		for (j = 0; j < units[i].L.n; j++) n += units[i].L.v[j]->kind == K_LABEL;
	for (i = 0; i < data.n; i++) n += !data.v[i]->dead && data.v[i]->label != NULL;
	return n;
}

void usage (void) {
	fprintf(stderr, "usage: asopt [-finline N] [-fno-dce] [-v] < in.asm > out.asm\n"
	    "  -finline N  inline functions of at most N instructions (0 = off, the default)\n"
	    "  -fno-dce    keep code that can not be reached\n"
	    "  -v          say what was done to stderr\n");
	exit(1);
}

/*	L: fjmp[u]gerrl i, n, E		    fjmp[u]gerrl i, n, E
 *	   body				L:  body
 *	   incr i			    floop[u]incrrl i, n, L
 *	   jmpl L			E:
 *	E:
 */
void rotate_loops (void) {
	Map mentions = {0};
	int u, i, j, k;

	count_mentions(&mentions);
	for (u = 0; u < nunits; u++) {
		Ln **l = units[u].L.v;
		int n = units[u].L.n;

		for (i = 0; i < n; i++) {
			Ln *top = l[i], *test, *inc = NULL, *back, *x;
			int t, uns, lit = 0, found = 0;

			if (top->kind != K_LABEL || INTMAP(map_get(&mentions, top->label)) != 1) continue;
			for (t = i + 1; t < n && l[t]->kind == K_TEXT; t++) ;
			if (t >= n) continue;
			test = l[t];
			uns = is(test, "fujmpgerrl", 3) || is(test, "fujmpgerll", 3);
			if (is(test, "fujmpgerll", 3) || is(test, "fjmpgerll", 3)) lit = 1;
			else if (!is(test, "fujmpgerrl", 3) && !is(test, "fjmpgerrl", 3)) continue;
			if (lit && (!isreg(test->arg[0]) || strtol(test->arg[0] + 1, NULL, 10) < 7)) continue;

			for (j = t + 1; j < n; j++)
				if (is(l[j], "jmpl", 1) && !strcmp(l[j]->arg[0], top->label)) break;
			if (j >= n) continue;
			back = l[j];

			for (k = j - 1; k > t && l[k]->kind == K_TEXT; k--) ;
			if (k > t && is(l[k], "incr", 1) && reg_eq(l[k]->arg[0], test->arg[0])) inc = l[k];
			if (!inc) continue;

			/* the loop has to fall out to where the test jumped */
			for (k = j + 1; k < n && (l[k]->kind == K_TEXT || l[k]->kind == K_LABEL); k++) {
				x = l[k];
				if (x->kind == K_LABEL && !strcmp(x->label, test->arg[2])) found = 1;
			}
			if (!found) continue;

			x = mk_insn(uns ? "fuloopincrrl" : "floopincrrl", test->arg[0],
			    lit ? "r4" : test->arg[1], top->label);
			l[j] = x;
			if (lit) {
				/* the load takes over the increment's line */
				*inc = *mk_insn("loadlr", test->arg[1], "r4", NULL);
			} else {
				inc->raw = xstrdup("");
				inc->kind = K_TEXT;
			}
			back->dead = 1;
			/* move the test above the label */
			memmove(&l[i + 1], &l[i], (size_t)(t - i) * sizeof *l);
			l[i] = test;
			i = t;
		}
	}
}

/* the passes below swap runs of instructions for one that does the same. they
 * come after inlining, which knows calls by their longhand shape */

/* the instruction before (dir -1) or after (dir 1) line i, passing only
 * comments; -1 if a label or anything else is in the way */
int adj_insn (LnVec *v, int i, int dir) {
	for (i += dir; i >= 0 && i < v->n; i += dir) {
		if (v->v[i]->dead || v->v[i]->kind == K_TEXT) continue;
		return v->v[i]->kind == K_INSN ? i : -1;
	}
	return -1;
}

void set_insn (Ln *l, const char *op, char **args, int nargs) {
	int i;

	l->op = xstrdup(op);
	l->nargs = nargs;
	for (i = 0; i < nargs; i++) l->arg[i] = args[i];
	regen(l);
}

/* push arg n-1 .. push arg 0, pushl n, pushl ret, jmpl|jmpr f
 *	=> callN... arg 0 .. arg n-1, f, ret */
void fuse_calls (LnVec *v) {
	int i, k;

	for (i = 0; i < v->n; i++) {
		Ln *jmp = v->v[i];
		int ret, cnt, at, at_arg[8], same = 1;
		char kinds[9] = {0}, op[32], *args[MAXARGS];
		long n;

		if (jmp->dead || (!is(jmp, "jmpl", 1) && !is(jmp, "jmpr", 1))) continue;
		if ((ret = adj_insn(v, i, -1)) < 0 || !is(v->v[ret], "pushl", 1)) continue;
		if ((cnt = adj_insn(v, ret, -1)) < 0 || !is(v->v[cnt], "pushl", 1)) continue;
		if (!numval(v->v[cnt]->arg[0], &n) || n < 0 || n > 8) continue;

		/* the nearest push is the first argument */
		for (at = cnt, k = 0; k < n; k++) {
			Opnd o;

			if ((at = adj_insn(v, at, -1)) < 0 || !push_opnd(v->v[at], &o)) break;
			at_arg[k] = at;
			kinds[k] = o.kind;
			args[k] = o.text;
			if (o.kind != kinds[0]) same = 0;
		}
		/* past two arguments there are only the single kind forms */
		if (k < n || (n > 2 && !same)) continue;

		snprintf(op, sizeof op, "fcall%ld%s%c%c", n, kinds,
		    jmp->op[3] == 'r' ? 'r' : 'l', 'l');
		args[n] = jmp->arg[0];
		args[n + 1] = v->v[ret]->arg[0];
		for (k = 0; k < n; k++) v->v[at_arg[k]]->dead = 1;
		v->v[cnt]->dead = v->v[ret]->dead = 1;
		set_insn(jmp, op, args, (int)n + 2);
	}
}

/* the register number that push/pop r names, if a range may hold it */
int save_reg (Ln *l, const char *op) {
	long r;

	if (l->dead || !is(l, op, 1) || !isreg(l->arg[0])) return -1;
	r = strtol(l->arg[0] + 1, NULL, 10);
	return r < 63 ? (int)r : -1;	/* restsll would not restore r63 */
}

/* pushr a, pushr a+1 .. pushr b => savesll a, b
 * popr b, popr b-1 .. popr a    => restsll a, b */
void fuse_saves (LnVec *v) {
	int i, j, next, pop;

	for (i = 0; i < v->n; i++)
		for (pop = 0; pop < 2; pop++) {
			const char *op = pop ? "popr" : "pushr";
			int step = pop ? -1 : 1, first = save_reg(v->v[i], op), last = first;
			char *args[2], a[24], b[24];

			if (first < 0) continue;
			for (j = i; last + step >= 0 && (next = adj_insn(v, j, 1)) >= 0 &&
			    save_reg(v->v[next], op) == last + step; j = next)
				last += step;
			if (last == first) continue;
			for (next = i; next != j; ) {
				next = adj_insn(v, next, 1);
				v->v[next]->dead = 1;
			}
			snprintf(a, sizeof a, "%d", pop ? last : first);
			snprintf(b, sizeof b, "%d", pop ? first : last);
			args[0] = xstrdup(a);
			args[1] = xstrdup(b);
			set_insn(v->v[i], pop ? "restsll" : "savesll", args, 2);
		}
}

const XForm *xform (Ln *l) {
	int i;

	for (i = 0; i < 6; i++)
		if (!l->dead && is(l, xforms[i].op, 3)) return &xforms[i];
	return NULL;
}

/* is l "i += k" or "i *= k"? gives "add" or "mul", and k */
const char *index_update (Ln *l, const char *i, char **k, int *kind) {
	const char *how;
	char *b;

	if (l->dead || l->vol || l->kind != K_INSN) return NULL;
	if ((is(l, "incr", 1) || is(l, "decr", 1)) && reg_eq(l->arg[0], i)) {
		*k = xstrdup(l->op[0] == 'i' ? "1" : "-1");
		*kind = 'l';
		return "add";
	}
	if (l->nargs != 3 || !reg_eq(l->arg[2], i)) return NULL;
	if (!strncmp(l->op, "add", 3)) how = "add";
	else if (!strncmp(l->op, "mul", 3)) how = "mul";
	else return NULL;
	if (strlen(l->op) != 6 || l->op[5] != 'r') return NULL;
	/* either side may be i; the other is the amount */
	if (l->op[3] == 'r' && reg_eq(l->arg[0], i)) { *kind = l->op[4]; b = l->arg[1]; }
	else if (l->op[4] == 'r' && reg_eq(l->arg[1], i)) { *kind = l->op[3]; b = l->arg[0]; }
	else return NULL;
	if (*kind != 'l' && *kind != 'r') return NULL;
	*k = b;
	return how;
}

/* arithmetic on registers that can't fault and leaves i alone, so that an
 * update of i may move up past it */
int passes_index (Ln *l, const char *i) {
	static const char *ok[] = { "add", "sub", "mul", "and", "or", "xor", NULL };
	int k, j;

	if (l->kind != K_INSN || l->vol || l->nargs != 3) return 0;
	for (k = 0; ok[k]; k++)
		if (!strncmp(l->op, ok[k], strlen(ok[k]))) break;
	if (!ok[k] || strchr(l->op + strlen(ok[k]), 'h')) return 0;
	for (j = 0; j < 3; j++)
		if (reg_eq(l->arg[j], i)) return 0;
	return 1;
}

/* the copy "loadrr i, t; incr i" ahead of an access through t */
int post_copy (LnVec *v, int at, const XForm *x, int *copy, int *upd, char **k, int *kind, const char **how) {
	Ln *a = v->v[at], *c;
	const char *t = a->arg[x->index], *i;
	int u, m;

	if (!isreg(t) || strtol(t + 1, NULL, 10) < 7) return 0;
	if ((u = adj_insn(v, at, -1)) < 0) return 0;
	/* a byte load clears its register first */
	if (!strcmp(a->op, "bloadxrrr") && is(v->v[u], "loadlr", 2) &&
	    reg_eq(v->v[u]->arg[1], a->arg[x->data]) && (u = adj_insn(v, u, -1)) < 0) return 0;
	if ((m = adj_insn(v, u, -1)) < 0) return 0;
	c = v->v[m];
	if (!is(c, "loadrr", 2) || !reg_eq(c->arg[1], t)) return 0;
	i = c->arg[0];
	if (reg_eq(i, t) || !(*how = index_update(v->v[u], i, k, kind))) return 0;
	/* the other operands must not see the difference */
	if (reg_eq(a->arg[x->base], i) || reg_eq(a->arg[x->base], t)) return 0;
	/* the data of a dw form is a double register, which can't clash */
	if (a->op[0] != 'd' && (reg_eq(a->arg[x->data], i) || reg_eq(a->arg[x->data], t))) return 0;
	if (*kind == 'r' && (reg_eq(*k, i) || reg_eq(*k, t))) return 0;
	*copy = m;
	*upd = u;
	return 1;
}

/* every mention of register t in the unit is part of such a copy */
int only_post_copies (LnVec *v, const char *t) {
	int i, j, uses = 0, covered = 0, copy, upd, kind;
	const char *how;
	char *k;

	for (i = 0; i < v->n; i++) {
		Ln *l = v->v[i];
		const XForm *x;

		if (l->dead || l->kind != K_INSN) continue;
		for (j = 0; j < l->nargs; j++) uses += isreg(l->arg[j]) && reg_eq(l->arg[j], t);
		if ((x = xform(l)) && reg_eq(l->arg[x->index], t) &&
		    post_copy(v, i, x, &copy, &upd, &k, &kind, &how))
			covered += 2;		/* the loadrr and the access */
	}
	return uses == covered;
}

void fuse_index (LnVec *v) {
	char *ok = xmalloc((size_t)v->n + 1);
	int i, j, copy, upd, kind;
	const char *how;
	char *k;

	/* decide the copies before changing any, as they vouch for each other */
	for (i = 0; i < v->n; i++) {
		const XForm *x = xform(v->v[i]);

		ok[i] = x && post_copy(v, i, x, &copy, &upd, &k, &kind, &how) &&
		    only_post_copies(v, v->v[i]->arg[x->index]);
	}
	for (i = 0; i < v->n; i++) {
		Ln *a = v->v[i];
		const XForm *x = xform(a);
		char op[32], *args[4];
		const char *tail;

		if (!x) continue;
		if (ok[i]) {
			/* the lines before are still as they were */
			if (!post_copy(v, i, x, &copy, &upd, &k, &kind, &how)) continue;
			a->arg[x->index] = v->v[copy]->arg[0];
			v->v[copy]->dead = v->v[upd]->dead = 1;
		} else {
			const char *idx = a->arg[x->index];

			how = NULL;
			for (j = i; (j = adj_insn(v, j, 1)) >= 0; ) {
				if ((how = index_update(v->v[j], idx, &k, &kind))) break;
				if (!passes_index(v->v[j], idx)) break;
			}
			if (!how) continue;
			/* a register amount must be the same here as down there */
			if (kind == 'r' && j != adj_insn(v, i, 1)) continue;
			v->v[j]->dead = 1;
		}
		tail = strstr(a->op, "xrr") ? strstr(a->op, "xrr") + 1 : strstr(a->op, "xdrr") + 1;
		snprintf(op, sizeof op, "f%.*s%s%s%c", (int)(tail - a->op), a->op, how, tail, kind);
		args[0] = a->arg[0];
		args[1] = a->arg[1];
		args[2] = a->arg[2];
		args[3] = k;
		set_insn(a, op, args, 4);
	}
	free(ok);
}

void fuse_stack_ops (void) {
	int u, i, n;

	for (u = 0; u < nunits; u++) {
		LnVec *v = &units[u].L;

		fuse_calls(v);
		fuse_saves(v);
		fuse_index(v);
		for (i = n = 0; i < v->n; i++)
			if (!v->v[i]->dead) v->v[n++] = v->v[i];
		v->n = n;
	}
}

char *optimize (const char *input, int n, int *nlabels) {
	char *text = xstrdup(input), *p;
	int i, j, in_data = 0;
	Map orig = {0};
	Buf out = {0};

	/* all the state is global, so start from nothing */
	memset(&code, 0, sizeof code);
	memset(&data, 0, sizeof data);
	units = NULL;
	nunits = 0;
	memset(&codelabels, 0, sizeof codelabels);
	memset(&unit_of, 0, sizeof unit_of);
	memset(&allnames, 0, sizeof allnames);
	memset(&gen_labels, 0, sizeof gen_labels);
	memset(&ncalls, 0, sizeof ncalls);
	memset(&nmentions, 0, sizeof nmentions);
	memset(&st, 0, sizeof st);
	inl_ctr = 0;

	for (p = text; *p; ) {
		char *e = strchr(p, '\n');

		if (e) *e = 0;
		parse_line(p, &in_data);
		if (!e) break;
		p = e + 1;
	}

	split_units();
	for (i = 0; i < nunits; i++)
		for (j = 0; j < units[i].L.n; j++)
			if (units[i].L.v[j]->kind == K_LABEL) {
				map_put(&codelabels, units[i].L.v[j]->label, MAPINT(1));
				map_put(&allnames, units[i].L.v[j]->label, MAPINT(1));
			}
	for (i = 0; i < data.n; i++)
		if (data.v[i]->label) map_put(&allnames, data.v[i]->label, MAPINT(1));
	count_mentions(&orig);

	if (do_dce) dce();

	if (n > 0) {
		inline_n = n;
		build_graph();
		count_mentions(&nmentions);
		for (i = 0; i < nunits; i++)
			for (j = 0; j < units[i].L.n; j++) {
				Site s;

				if (match_call(units[i].L.v, units[i].L.n, j, &s, 0))
					map_put(&ncalls, s.callee, MAPINT(INTMAP(map_get(&ncalls, s.callee)) + 1));
			}
		for (i = 0; i < norder; i++) {
			Unit *u = &units[order[i]];

			inline_into(u);
			u->analyzed = 1;
			if (!u->recursive) analyze(u);
			else { u->f.ok = 0; u->f.why = "recursive"; }
			if (verbose && u->name && !u->f.ok)
				fprintf(stderr, "asopt: %s can not be inlined: %s\n", u->name, u->f.why);
		}
		if (do_dce) dce();
	}

	rotate_loops();
	fuse_stack_ops();
	drop_orphans(&orig);
	*nlabels = count_labels();
	if (verbose)
		fprintf(stderr, "asopt: %d calls inlined, %d functions and %d instructions removed, "
		    "%d data blocks removed, %d labels dropped, %d labels now\n", st.inlined, st.removed_units,
		    st.removed_insns, st.removed_data, st.dropped_labels, *nlabels);

	for (i = 0; i < nunits; i++)
		for (j = 0; j < units[i].L.n; j++) { bputs(&out, units[i].L.v[j]->raw); bputc(&out, '\n'); }
	for (i = 0; i < data.n; i++)
		if (!data.v[i]->dead) { bputs(&out, data.v[i]->raw); bputc(&out, '\n'); }
	return xstrdup(bstr(&out));
}

int main (int argc, char **argv) {
	char *text, *out;
	int i, n, nlabels;

	for (i = 1; i < argc; i++) {
		char *a = argv[i], *num = NULL;

		if (!strcmp(a, "-finline") && i + 1 < argc) num = argv[++i];
		else if (!strncmp(a, "-finline=", 9)) num = a + 9;
		else if (!strcmp(a, "-fno-dce")) { do_dce = 0; continue; }
		else if (!strcmp(a, "-fdce")) { do_dce = 1; continue; }
		else if (!strcmp(a, "-v")) { verbose = 1; continue; }
		else usage();
		{
			long v;

			if (!numval(num, &v) || v < 0 || v > 100000) die("-finline wants a number from 0 up, not '%s'", num);
			inline_n = (int)v;
		}
	}

	text = read_all(stdin);

	n = inline_n;
	for (;;) {
		out = optimize(text, n, &nlabels);
		if (nlabels <= MAX_LABELS || n == 0) break;
		fprintf(stderr, "asopt: -finline %d needs %d labels and the assembler allows %d, trying %d\n",
		    n, nlabels, MAX_LABELS, n / 2);
		n /= 2;
	}
	if (nlabels > MAX_LABELS)
		fprintf(stderr, "asopt: warning: %d labels, but the assembler allows %d\n", nlabels, MAX_LABELS);
	fputs(out, stdout);
	return 0;
}
