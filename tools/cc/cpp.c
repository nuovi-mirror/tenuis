#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <time.h>
#include <sys/stat.h>
#include "helper.h"
#include "cpp.h"

void die(const char *fmt, ...) {
	va_list ap;
	va_start(ap, fmt);
	fprintf(stderr, "cpp: ");
	vfprintf(stderr, fmt, ap);
	fputc('\n', stderr);
	va_end(ap);
	errors++;
}

char *read_line(FILE *fp) {
	struct Buf b = {0};
	int c;
	while ((c = fgetc(fp)) != EOF) {
		putc_b(&b, c);
		if (c == '\n') break;
	}
	if (!b.len && c == EOF) {
		free(b.s);
		return NULL;
	}
	return bstr(&b);
}

int ident_start(int c) {
	return isalpha((unsigned char)c) || c == '_';
}

int ident_char(int c) {
	return isalnum((unsigned char)c) || c == '_';
}

int macro_index(const char *name) {
	unsigned long i;
	for (i = 0; i < nmacros; i++)
		if (strcmp(macros[i].name, name) == 0) return (int)i;
	return -1;
}

int macro_defined(const char *name) {
	return macro_index(name) >= 0;
}

void undefine_macro(const char *name) {
	int i = macro_index(name);
	if (i < 0) return;
	free(macros[i].name);
	macros[i] = macros[--nmacros];
}

void *xalloc(unsigned long n) {
	void *p = calloc(1, n);
	if (!p) { perror("cpp: calloc"); exit(1); }
	return p;
}

char *copy_range(const char *s, unsigned long n) {
	char *r = xalloc(n + 1);
	memcpy(r, s, n);
	return r;
}

void append(struct List *l, struct Token *t) {
	t->next = NULL;
	if (l->tail) l->tail->next = t;
	else l->head = t;
	l->tail = t;
}

struct Token *copy_token(const struct Token *t) {
	struct Token *r = xalloc(sizeof *r);
	*r = *t;
	r->next = NULL;
	return r;
}

/* Length of the token starting at p, which is not whitespace. */
unsigned long token_length(const char *p, int *kind) {
	const char *q = p;
	unsigned long i;

	if (ident_start((unsigned char)*p)) {
		while (ident_char((unsigned char)*q)) q++;
		*kind = T_IDENT;
	} else if (isdigit((unsigned char)*p) || (*p == '.' && isdigit((unsigned char)p[1]))) {
		for (q++; ident_char((unsigned char)*q) || *q == '.'
			|| ((*q == '+' || *q == '-') && strchr("eEpP", q[-1])); q++) ;
		*kind = T_NUMBER;
	} else if (*p == '"' || *p == '\'') {
		for (q++; *q && *q != '\n' && *q != *p; q++)
			if (*q == '\\' && q[1]) q++;
		if (*q == *p) q++;
		*kind = T_QUOTED;
	} else {
		*kind = T_PUNCT;
		for (i = 0; i < sizeof puncts / sizeof puncts[0]; i++)
			if (strncmp(p, puncts[i], strlen(puncts[i])) == 0) return strlen(puncts[i]);
		return 1;
	}
	return (unsigned long)(q - p);
}

/* Split s into tokens. With eof set, a final token holds trailing whitespace. */
struct Token *tokenize(const char *s, int line, int eof) {
	struct List l = {0};

	for (;;) {
		const char *start = s;
		struct Token *t;
		unsigned long n = 0;
		int kind = T_EOF, at;

		while (isspace((unsigned char)*s)) {
			if (*s == '\n') line++;
			s++;
		}
		at = line;
		if (!*s && !eof) break;
		if (*s) n = token_length(s, &kind);
		t = xalloc(sizeof *t);
		t->kind = kind;
		t->line = at;
		t->ws = copy_range(start, (unsigned long)(s - start));
		t->text = copy_range(s, n);
		append(&l, t);
		if (!*s) break;
		s += n;
	}
	return l.head;
}

int is_punct(const struct Token *t, const char *s) {
	return t && t->kind == T_PUNCT && strcmp(t->text, s) == 0;
}

int hidden(const struct Hide *h, const char *name) {
	for (; h; h = h->next)
		if (strcmp(h->name, name) == 0) return 1;
	return 0;
}

struct Hide *hide_add(struct Hide *h, const char *name) {
	struct Hide *r;
	if (hidden(h, name)) return h;
	r = xalloc(sizeof *r);
	r->name = name;
	r->next = h;
	return r;
}

int param_index(const struct Macro *m, const struct Token *t) {
	int i;
	if (!m->funclike || !t || t->kind != T_IDENT) return -1;
	for (i = 0; i < m->nparams; i++)
		if (strcmp(m->params[i], t->text) == 0) return i;
	return -1;
}

/* Parse what follows the name in a #define. */
void define_macro(const char *name, const char *rest, int line) {
	struct Macro m = {0};
	struct Token *t;
	int i;

	m.name = xstrdup(name);
	if (*rest == '(') {
		m.funclike = 1;
		rest++;
		for (;;) {
			const char *start;
			char *param;

			while (isspace((unsigned char)*rest)) rest++;
			if (*rest == ')' && !m.nparams) break;
			start = rest;
			if (strncmp(rest, "...", 3) == 0) {
				m.variadic = 1;
				param = xstrdup("__VA_ARGS__");
				rest += 3;
			} else {
				if (!ident_start((unsigned char)*rest)) goto bad;
				while (ident_char((unsigned char)*rest)) rest++;
				param = copy_range(start, (unsigned long)(rest - start));
			}
			for (i = 0; i < m.nparams; i++)
				if (strcmp(m.params[i], param) == 0) goto bad;
			m.params = xrealloc(m.params, (m.nparams + 1) * sizeof *m.params);
			m.params[m.nparams++] = param;
			while (isspace((unsigned char)*rest)) rest++;
			if (*rest == ')') break;
			if (*rest != ',' || m.variadic) goto bad;
			rest++;
		}
		rest++;
	}
	m.body = tokenize(rest, line, 0);
	if (m.body) m.body->ws = "";
	for (t = m.body; t; t = t->next) {
		if (is_punct(t, "##") && (t == m.body || !t->next)) {
			die("%s:%d: '##' at the edge of a macro", current_file, line);
			return;
		}
		if (m.funclike && is_punct(t, "#") && param_index(&m, t->next) < 0) {
			die("%s:%d: '#' is not followed by a parameter", current_file, line);
			return;
		}
	}
	i = macro_index(name);
	if (i < 0) {
		macros = xrealloc(macros, (nmacros + 1) * sizeof *macros);
		i = (int)nmacros++;
	}
	macros[i] = m;
	return;
bad:
	die("%s:%d: malformed macro parameter list", current_file, line);
}

/* The # operator. */
struct Token *stringize(const struct Token *arg) {
	struct Buf b = {0};
	struct Token *r = xalloc(sizeof *r);
	const struct Token *t;
	const char *p;

	putc_b(&b, '"');
	for (t = arg; t; t = t->next) {
		if (t != arg && *t->ws) putc_b(&b, ' ');
		for (p = t->text; *p; p++) {
			if (t->kind == T_QUOTED && (*p == '"' || *p == '\\')) putc_b(&b, '\\');
			putc_b(&b, *p);
		}
	}
	putc_b(&b, '"');
	r->kind = T_QUOTED;
	r->ws = "";
	r->text = bstr(&b);
	return r;
}

/* The ## operator: merge b into a. */
void paste(struct Token *a, const struct Token *b, int line) {
	struct Buf s = {0};
	int kind;

	if (b->kind == T_PLACEMARKER) return;
	if (a->kind == T_PLACEMARKER) {
		a->kind = b->kind;
		a->text = b->text;
		a->hide = b->hide;
		return;
	}
	putn(&s, a->text, strlen(a->text));
	putn(&s, b->text, strlen(b->text));
	a->text = bstr(&s);
	if (token_length(a->text, &kind) != strlen(a->text))
		die("%s:%d: '##' gives invalid token '%s'", current_file, line, a->text);
	a->kind = kind;
}


/* The value of __FILE__ or __LINE__ at the given line. */
struct Token *builtin_token(int which, int line) {
	struct Token *r = xalloc(sizeof *r);
	struct Buf b = {0};

	if (which == BUILTIN_LINE) {
		char num[32];

		snprintf(num, sizeof num, "%d", line);
		putn(&b, num, strlen(num));
		r->kind = T_NUMBER;
	} else {
		const char *p;

		putc_b(&b, '"');
		for (p = current_file; *p; p++) {
			if (*p == '"' || *p == '\\') putc_b(&b, '\\');
			putc_b(&b, *p);
		}
		putc_b(&b, '"');
		r->kind = T_QUOTED;
	}
	r->ws = "";
	r->text = bstr(&b);
	return r;
}

/* Build the replacement list for one use of a macro. */
struct Token *substitute(const struct Macro *m, struct Token **args, int line) {
	struct List out = {0}, r = {0};
	const struct Token *t, *a;
	struct Token *c, *next;
	int i;

	for (t = m->body; t; t = t->next) {
		if (m->funclike && is_punct(t, "#")) {
			c = stringize(args[param_index(m, t->next)]);
			c->ws = t->ws;
			append(&out, c);
			t = t->next;
		} else if (is_punct(t, "##")) {
			t = t->next;
			i = param_index(m, t);
			if (i < 0) paste(out.tail, t, line);
			else if (args[i]) {
				paste(out.tail, args[i], line);
				for (a = args[i]->next; a; a = a->next) append(&out, copy_token(a));
			}
		} else if ((i = param_index(m, t)) >= 0) {
			struct List copy = {0};
			int raw = is_punct(t->next, "##");

			for (a = args[i]; a; a = a->next) append(&copy, copy_token(a));
			/* operands of ## are not expanded first */
			c = raw ? copy.head : expand_tokens(copy.head, 0, NULL);
			if (c) c->ws = t->ws;
			else if (raw) {
				c = xalloc(sizeof *c);
				c->kind = T_PLACEMARKER;
				c->ws = t->ws;
				c->text = "";
			}
			for (; c; c = next) {
				next = c->next;
				append(&out, c);
			}
		} else {
			append(&out, copy_token(t));
		}
	}
	for (c = out.head; c; c = next) {
		next = c->next;
		if (c->kind != T_PLACEMARKER) append(&r, c);
	}
	return r.head;
}

struct Token *read_args(const struct Macro *m, struct Token *open, struct Token ***args, int *count, int *newlines) {
	struct List cur = {0};
	struct Token *t, *next, **v = NULL;
	int n = 0, depth = 0;
	const char *p;

	for (p = open->ws; *p; p++) *newlines += *p == '\n';
	for (t = open->next; t && t->kind != T_EOF; t = next) {
		next = t->next;
		if (strchr(t->ws, '\n')) {
			for (p = t->ws; *p; p++) *newlines += *p == '\n';
			t->ws = " ";
		}
		if (!depth && (is_punct(t, ")")
			|| (is_punct(t, ",") && !(m->variadic && n >= m->nparams - 1)))) {
			v = xrealloc(v, (n + 1) * sizeof *v);
			v[n++] = cur.head;
			if (cur.head) cur.head->ws = "";
			if (is_punct(t, ")")) {
				/* F() is no arguments for F(), one empty one for F(x) */
				if (!m->nparams && n == 1 && !v[0]) n = 0;
				/* the variadic part may be left out */
				if (m->variadic && n == m->nparams - 1) {
					v = xrealloc(v, (n + 1) * sizeof *v);
					v[n++] = NULL;
				}
				*args = v;
				*count = n;
				return t;
			}
			memset(&cur, 0, sizeof cur);
			continue;
		}
		if (is_punct(t, "(")) depth++;
		if (is_punct(t, ")")) depth--;
		append(&cur, copy_token(t));
	}
	return NULL;
}

struct Token *expand_tokens(struct Token *in, int top, int *owed) {
	struct List out = {0};

	while (in) {
		struct Token *t = in, *rest = t->next, *body, *c, **args = NULL;
		const struct Macro *m;
		struct Hide *hide, *h;
		int i = t->kind == T_IDENT ? macro_index(t->text) : -1;

		if (i < 0 || hidden(t->hide, t->text)
			|| (macros[i].funclike && !is_punct(rest, "("))) {
			if (top && *owed && (t->kind == T_EOF || strchr(t->ws, '\n'))) {
				struct Buf b = {0};
				while (*owed) { putc_b(&b, '\n'); (*owed)--; }
				putn(&b, t->ws, strlen(t->ws));
				t->ws = bstr(&b);
			}
			append(&out, t);
			in = rest;
			continue;
		}
		m = &macros[i];
		if (m->funclike) {
			struct Token *close;
			int count = 0, newlines = 0;

			close = read_args(m, rest, &args, &count, &newlines);
			if (!close || count != m->nparams) {
				die("%s:%d: %s '%s'", current_file, t->line,
					close ? "wrong number of arguments for" : "unterminated call of",
					m->name);
				append(&out, t);
				in = rest;
				continue;
			}
			if (top) *owed += newlines;
			rest = close->next;
			hide = NULL;
			for (h = t->hide; h; h = h->next)
				if (hidden(close->hide, h->name)) hide = hide_add(hide, h->name);
		} else hide = t->hide;
		hide = hide_add(hide, m->name);
		body = m->builtin ? builtin_token(m->builtin, t->line)
			: substitute(m, args, t->line);
		if (!body) {
			/* keep the spacing of a call that expands to nothing */
			if (rest && !*rest->ws) rest->ws = t->ws;
			else if (rest && strchr(t->ws, '\n')) {
				struct Buf b = {0};
				putn(&b, t->ws, strlen(t->ws));
				putn(&b, rest->ws, strlen(rest->ws));
				rest->ws = bstr(&b);
			}
			in = rest;
			continue;
		}
		body->ws = t->ws;
		for (c = body; ; c = c->next) {
			c->line = t->line;
			for (h = hide; h; h = h->next) c->hide = hide_add(c->hide, h->name);
			if (!c->next) break;
		}
		c->next = rest; /* rescan together with what follows */
		in = body;
	}
	return out.head;
}

/* Would writing b right after a read back as something else? */
int would_join(const struct Token *a, const struct Token *b) {
	struct Buf s = {0};
	int kind, join;

	if (!*b->text) return 0;
	putn(&s, a->text, strlen(a->text));
	putn(&s, b->text, strlen(b->text));
	bstr(&s);
	join = token_length(s.s, &kind) > strlen(a->text)
		|| (!strcmp(a->text, "/") && (*b->text == '/' || *b->text == '*'));
	free(s.s);
	return join;
}

/* Expand src, which starts at the given line, into a new string. */
char *expand_text(const char *src, int line) {
	struct Buf out = {0};
	struct Token *t, *prev = NULL;
	int owed = 0;

	for (t = expand_tokens(tokenize(src, line, 1), 1, &owed); t; prev = t, t = t->next) {
		putn(&out, t->ws, strlen(t->ws));
		if (prev && !*t->ws && (prev->hide || t->hide) && would_join(prev, t))
			putc_b(&out, ' ');
		putn(&out, t->text, strlen(t->text));
	}
	return bstr(&out);
}

char *trim(char *s) {
	char *end;
	while (isspace((unsigned char)*s)) s++;
	end = s + strlen(s);
	while (end > s && isspace((unsigned char)end[-1])) *--end = '\0';
	return s;
}

char *join_path(const char *a, const char *b) {
	struct Buf out = {0};
	if (a && *a) {
		putn(&out, a, strlen(a));
		if (out.len && out.s[out.len - 1] != '/') putc_b(&out, '/');
	}
	putn(&out, b, strlen(b));
	return bstr(&out);
}

char *directory_of(const char *path) {
	const char *slash = strrchr(path, '/');
	if (!slash) return xstrdup(""); /* so __FILE__ has no "./" prefix */
	if (slash == path) return xstrdup("/");
	{
		unsigned long n = (unsigned long)(slash - path);
		char *s = malloc(n + 1);
		if (!s) { perror("cpp: malloc"); exit(1); }
		memcpy(s, path, n);
		s[n] = '\0';
		return s;
	}
}

FILE *open_include(const char *name, const char *from, char **resolved) {
	FILE *fp;
	char *path;
	unsigned long i;

	path = join_path(directory_of(from), name);
	fp = fopen(path, "r");
	if (fp) { *resolved = path; return fp; }
	free(path);

	fp = fopen(name, "r");
	if (fp) { *resolved = xstrdup(name); return fp; }

	for (i = 0; i < nincdirs; i++) {
		path = join_path(incdirs[i], name);
		fp = fopen(path, "r");
		if (fp) { *resolved = path; return fp; }
		free(path);
	}
	return NULL;
}

/* Files that contain #pragma once, identified by device and inode. */
int seen_once(const char *path) {
	struct stat st;
	unsigned long i;

	if (stat(path, &st) != 0) return 0;
	for (i = 0; i < nonce; i++)
		if (once[i].st_dev == st.st_dev && once[i].st_ino == st.st_ino) return 1;
	return 0;
}

void mark_once(const char *path) {
	struct stat st;

	if (seen_once(path) || stat(path, &st) != 0) return;
	once = xrealloc(once, (nonce + 1) * sizeof *once);
	once[nonce++] = st;
}

int process_include(const char *arg, int depth) {
	char *name, *resolved = NULL;
	const char *end;
	FILE *fp;
	int rc;

	arg = trim((char *)arg);
	/* anything else is a macro that must expand to one of the two forms */
	if (*arg && *arg != '"' && *arg != '<')
		arg = trim(expand_text(arg, 0));
	if (*arg != '"' && *arg != '<') {
		die("%s: malformed #include", current_file);
		return -1;
	}
	end = strchr(arg + 1, *arg == '"' ? '"' : '>');
	if (!end || *trim((char *)end + 1)) {
		die("%s: malformed #include", current_file);
		return -1;
	}
	name = malloc((unsigned long)(end - arg));
	if (!name) { perror("cpp: malloc"); exit(1); }
	memcpy(name, arg + 1, (unsigned long)(end - arg - 1));
	name[end - arg - 1] = '\0';

	fp = open_include(name, current_file, &resolved);
	if (!fp) {
		die("%s: cannot find include file '%s'", current_file, name);
		free(name);
		return -1;
	}
	rc = seen_once(resolved) ? 0 : process_file(fp, resolved, depth + 1);
	fclose(fp);
	free(name);
	free(resolved);
	return rc;
}

/* Read one line, joining any that end in a backslash. */
char *read_spliced(FILE *fp, int *nlines) {
	struct Buf b = {0};
	char *line;
	int got = 0;

	while ((line = read_line(fp)) != NULL) {
		unsigned long n = strlen(line), end = n;
		int splice = 0;

		(*nlines)++;
		got = 1;
		if (end && line[end - 1] == '\n') {
			end--;
			if (end && line[end - 1] == '\r') end--;
			splice = end && line[end - 1] == '\\';
		}
		putn(&b, line, splice ? end - 1 : n);
		free(line);
		if (!splice) return bstr(&b);
	}
	if (got) return bstr(&b); /* file ended after a backslash */
	free(b.s);
	return NULL;
}

char *read_logical_line(FILE *fp, int start, int *nlines) {
	struct Buf out = {0};
	char *line;
	const char *p;
	int quote = 0, escape = 0, comment = 0;

	*nlines = 0;
	line = read_spliced(fp, nlines);
	if (!line) return NULL;

	for (;;) {
		for (p = line; *p;) {
			if (comment) {
				if (p[0] == '*' && p[1] == '/') {
					comment = 0;
					putc_b(&out, ' ');
					p += 2;
				} else p++;
			} else if (quote) {
				if (escape) escape = 0;
				else if (*p == '\\') escape = 1;
				else if (*p == quote) quote = 0;
				putc_b(&out, *p++);
			} else if (p[0] == '/' && p[1] == '/') {
				putc_b(&out, ' ');
				if (strchr(p, '\n')) putc_b(&out, '\n');
				break;
			} else if (p[0] == '/' && p[1] == '*') {
				comment = 1;
				p += 2;
			} else {
				if (*p == '"' || *p == '\'') quote = *p;
				putc_b(&out, *p++);
			}
		}
		free(line);
		if (!comment) break;
		line = read_spliced(fp, nlines);
		if (!line) {
			die("%s:%d: unterminated comment", current_file, start);
			break;
		}
	}
	return bstr(&out);
}

/* Evaluator for #if and #elif expressions, in signed long long. */
void expr_fail(struct Expr *e, const char *msg) {
	if (!e->error) e->error = msg;
	e->p += strlen(e->p); /* stop parsing */
}

int expr_eat(struct Expr *e, const char *tok) {
	while (isspace((unsigned char)*e->p)) e->p++;
	if (strncmp(e->p, tok, strlen(tok)) != 0) return 0;
	e->p += strlen(tok);
	return 1;
}

long long expr_char(struct Expr *e) {
	const char *esc = "n\nt\tr\ra\ab\bf\fv\v\\\\''\"\"??";
	long v = 0;
	int c = (unsigned char)*e->p;

	if (!c || c == '\'') { expr_fail(e, "bad character constant"); return 0; }
	e->p++;
	if (c != '\\') v = c;
	else if (*e->p == 'x') {
		char *end;
		v = strtol(e->p + 1, &end, 16);
		if (end == e->p + 1) expr_fail(e, "bad escape");
		else e->p = end;
	} else if (*e->p >= '0' && *e->p <= '7') {
		int n;
		for (n = 0; n < 3 && *e->p >= '0' && *e->p <= '7'; n++)
			v = v * 8 + (*e->p++ - '0');
	} else {
		unsigned long i;
		for (i = 0; esc[i] && esc[i] != *e->p; i += 2) ;
		if (!*e->p || !esc[i]) { expr_fail(e, "bad escape"); return 0; }
		v = (unsigned char)esc[i + 1];
		e->p++;
	}
	if (*e->p != '\'') { expr_fail(e, "bad character constant"); return 0; }
	e->p++;
	return v;
}

long long expr_unary(struct Expr *e, int live) {
	long long v;

	if (expr_eat(e, "!")) return !expr_unary(e, live);
	if (expr_eat(e, "~")) return ~expr_unary(e, live);
	if (expr_eat(e, "-")) return (long long)(0ULL - (unsigned long long)expr_unary(e, live));
	if (expr_eat(e, "+")) return expr_unary(e, live);
	if (expr_eat(e, "(")) {
		v = expr_ternary(e, live);
		if (!expr_eat(e, ")")) expr_fail(e, "missing ')'");
		return v;
	}
	if (expr_eat(e, "'")) return expr_char(e);
	if (isdigit((unsigned char)*e->p)) {
		char *end;
		v = (long long)strtoull(e->p, &end, 0);
		while (*end && strchr("uUlL", *end)) end++;
		if (ident_char((unsigned char)*end) || *end == '.') {
			expr_fail(e, "bad number");
			return 0;
		}
		e->p = end;
		return v;
	}
	/* identifiers left after expansion are 0 */
	if (ident_start((unsigned char)*e->p)) {
		while (ident_char((unsigned char)*e->p)) e->p++;
		return 0;
	}
	expr_fail(e, "expected a value");
	return 0;
}

long long expr_binary(struct Expr *e, int min, int live) {
	/* two-character operators come first so they match whole */
	static const struct { const char *s; int prec; } ops[] = {
		{"||", 1}, {"&&", 2}, {"==", 6}, {"!=", 6}, {"<=", 7}, {">=", 7},
		{"<<", 8}, {">>", 8}, {"|", 3}, {"^", 4}, {"&", 5}, {"<", 7},
		{">", 7}, {"+", 9}, {"-", 9}, {"*", 10}, {"/", 10}, {"%", 10}
	};
	long long a = expr_unary(e, live), b;
	unsigned long i, n = sizeof ops / sizeof ops[0];

	for (;;) {
		const char *op;
		unsigned long long x, y;
		int rlive = live;

		while (isspace((unsigned char)*e->p)) e->p++;
		for (i = 0; i < n; i++)
			if (strncmp(e->p, ops[i].s, strlen(ops[i].s)) == 0) break;
		if (i == n || ops[i].prec < min) return a;
		op = ops[i].s;
		e->p += strlen(op);
		if (!strcmp(op, "||")) rlive = live && !a;
		if (!strcmp(op, "&&")) rlive = live && a;
		b = expr_binary(e, ops[i].prec + 1, rlive);
		x = (unsigned long long)a;
		y = (unsigned long long)b;

		if (!strcmp(op, "||")) a = a || b;
		else if (!strcmp(op, "&&")) a = a && b;
		else if (!strcmp(op, "==")) a = a == b;
		else if (!strcmp(op, "!=")) a = a != b;
		else if (!strcmp(op, "<=")) a = a <= b;
		else if (!strcmp(op, ">=")) a = a >= b;
		else if (!strcmp(op, "<<")) a = y < 64 ? (long long)(x << y) : 0;
		else if (!strcmp(op, ">>")) a = y < 64 ? a >> y : 0;
		else if (!strcmp(op, "|")) a = a | b;
		else if (!strcmp(op, "^")) a = a ^ b;
		else if (!strcmp(op, "&")) a = a & b;
		else if (!strcmp(op, "<")) a = a < b;
		else if (!strcmp(op, ">")) a = a > b;
		else if (!strcmp(op, "+")) a = (long long)(x + y);
		else if (!strcmp(op, "-")) a = (long long)(x - y);
		else if (!strcmp(op, "*")) a = (long long)(x * y);
		else if (!b) {
			if (live) expr_fail(e, "division by zero");
			a = 0;
		} else if (b == -1) a = op[0] == '/' ? (long long)(0ULL - x) : 0;
		else a = op[0] == '/' ? a / b : a % b;
	}
}

long long expr_ternary(struct Expr *e, int live) {
	long long c = expr_binary(e, 1, live), a, b;

	if (!expr_eat(e, "?")) return c;
	a = expr_ternary(e, live && c);
	if (!expr_eat(e, ":")) expr_fail(e, "missing ':'");
	b = expr_ternary(e, live && !c);
	return c ? a : b;
}

/* Replace defined X and defined(X) with 1 or 0, before macro expansion. */
char *replace_defined(const char *p) {
	struct Buf out = {0};
	int quote = 0, escape = 0;

	while (*p) {
		if (quote) {
			if (escape) escape = 0;
			else if (*p == '\\') escape = 1;
			else if (*p == quote) quote = 0;
			putc_b(&out, *p++);
		} else if (ident_char((unsigned char)*p)) {
			const char *start = p, *name;
			unsigned long len;
			char *copy;
			int paren;

			while (ident_char((unsigned char)*p)) p++;
			if (p - start != 7 || strncmp(start, "defined", 7) != 0) {
				putn(&out, start, (unsigned long)(p - start));
				continue;
			}
			while (isspace((unsigned char)*p)) p++;
			paren = *p == '(';
			if (paren) p++;
			while (isspace((unsigned char)*p)) p++;
			if (!ident_start((unsigned char)*p)) goto bad;
			name = p;
			while (ident_char((unsigned char)*p)) p++;
			len = (unsigned long)(p - name);
			if (paren) {
				while (isspace((unsigned char)*p)) p++;
				if (*p++ != ')') goto bad;
			}
			copy = xstrdup(name);
			copy[len] = '\0';
			putn(&out, macro_defined(copy) ? " 1 " : " 0 ", 3);
			free(copy);
		} else {
			if (*p == '"' || *p == '\'') quote = *p;
			putc_b(&out, *p++);
		}
	}
	return bstr(&out);
bad:
	free(out.s);
	return NULL;
}

/* Is the expression of an #if or #elif true? Errors count as false. */
int eval_condition(const char *text, int line_no) {
	char *replaced, *expanded;
	struct Expr e;
	long long v;

	replaced = replace_defined(text);
	if (!replaced) {
		die("%s:%d: malformed 'defined'", current_file, line_no);
		return 0;
	}
	expanded = expand_text(replaced, line_no);
	e.p = expanded;
	e.error = NULL;
	v = expr_ternary(&e, 1);
	while (isspace((unsigned char)*e.p)) e.p++;
	if (*e.p) expr_fail(&e, "unexpected text after expression");
	if (e.error) die("%s:%d: %s in condition", current_file, line_no, e.error);
	free(replaced);
	free(expanded);
	return !e.error && v != 0;
}

/* Expand and write out the code lines gathered since the last directive. */
void flush_text(struct Buf *text, int start) {
	char *expanded;

	if (!text->len) return;
	expanded = expand_text(bstr(text), start);
	fputs(expanded, stdout);
	free(expanded);
	free(text->s);
	memset(text, 0, sizeof *text);
}

int process_file(FILE *fp, const char *filename, int depth) {
	struct Cond conds[256];
	int nconds = 0, active = 1, line_no = 1, nlines = 0, i;
	char *line;
	const char *saved_file = current_file;
	struct Buf text = {0};
	int text_line = 1;

	if (depth >= MAX_INCLUDE_DEPTH) {
		die("include nesting exceeds %d at %s", MAX_INCLUDE_DEPTH, filename);
		return -1;
	}
	current_file = filename;

	while ((line = read_logical_line(fp, line_no, &nlines)) != NULL) {
		char *p = line;
		while (*p == ' ' || *p == '\t') p++;

		if (*p == '#') {
			char directive[32], name[256];
			char *arg, *q;
			unsigned long n = 0;
			flush_text(&text, text_line);
			p++;
			while (*p == ' ' || *p == '\t') p++;
			while (ident_char((unsigned char)*p) && n + 1 < sizeof directive)
				directive[n++] = *p++;
			directive[n] = '\0';
			arg = trim(p);

			if (strcmp(directive, "ifdef") == 0 || strcmp(directive, "ifndef") == 0) {
				int yes;
				q = arg;
				n = 0;
				while (ident_char((unsigned char)*q) && n + 1 < sizeof name)
					name[n++] = *q++;
				name[n] = '\0';
				if (!n || *trim(q)) die("%s:%d: malformed #%s", filename, line_no, directive);
				yes = macro_defined(name);
				if (strcmp(directive, "ifndef") == 0) yes = !yes;
				if (nconds >= (int)(sizeof conds / sizeof conds[0])) {
					die("%s:%d: conditional nesting too deep", filename, line_no);
				} else {
					conds[nconds].parent_active = active;
					conds[nconds].condition = yes;
					conds[nconds].seen_else = 0;
					nconds++;
					active = active && yes;
				}
			} else if (strcmp(directive, "if") == 0) {
				if (nconds >= (int)(sizeof conds / sizeof conds[0])) {
					die("%s:%d: conditional nesting too deep", filename, line_no);
				} else {
					/* skipped blocks are not evaluated */
					int yes = active && eval_condition(arg, line_no);

					conds[nconds].parent_active = active;
					conds[nconds].condition = yes;
					conds[nconds].seen_else = 0;
					nconds++;
					active = yes;
				}
			} else if (strcmp(directive, "elif") == 0 || strcmp(directive, "elseif") == 0) {
				if (!nconds || conds[nconds - 1].seen_else)
					die("%s:%d: #%s without #if or after #else", filename, line_no, directive);
				else {
					struct Cond *c = &conds[nconds - 1];

					/* condition records whether any branch has been taken */
					active = c->parent_active && !c->condition
						&& eval_condition(arg, line_no);
					if (active) c->condition = 1;
				}
			} else if (strcmp(directive, "else") == 0) {
				if (!nconds || conds[nconds - 1].seen_else)
					die("%s:%d: unmatched or duplicate #else", filename, line_no);
				else {
					conds[nconds - 1].seen_else = 1;
					active = conds[nconds - 1].parent_active && !conds[nconds - 1].condition;
				}
			} else if (strcmp(directive, "endif") == 0) {
				if (!nconds) die("%s:%d: unmatched #endif", filename, line_no);
				else {
					active = conds[nconds - 1].parent_active;
					nconds--;
				}
			} else if (!active) {
				/* Ignore non-conditional directives in inactive branches. */
			} else if (strcmp(directive, "define") == 0) {
				q = arg;
				n = 0;
				while (ident_char((unsigned char)*q) && n + 1 < sizeof name)
					name[n++] = *q++;
				name[n] = '\0';
				if (!n || !ident_start((unsigned char)name[0]))
					die("%s:%d: malformed #define", filename, line_no);
				else
					define_macro(name, q, line_no);
			} else if (strcmp(directive, "undef") == 0) {
				q = arg;
				n = 0;
				while (ident_char((unsigned char)*q) && n + 1 < sizeof name)
					name[n++] = *q++;
				name[n] = '\0';
				if (!n || !ident_start((unsigned char)name[0]) || *trim(q))
					die("%s:%d: malformed #undef", filename, line_no);
				else
					undefine_macro(name);
			} else if (strcmp(directive, "error") == 0) {
				die("%s:%d: #error %s", filename, line_no, arg);
			} else if (strcmp(directive, "pragma") == 0) {
				/* unknown pragmas are ignored */
				if (strcmp(arg, "once") == 0) mark_once(filename);
			} else if (strcmp(directive, "include") == 0) {
				process_include(arg, depth);
			} else if (*directive) {
				die("%s:%d: unsupported directive #%s", filename, line_no, directive);
			} else {
				die("%s:%d: empty preprocessor directive", filename, line_no);
			}
		} else if (active) {
			if (!text.len) text_line = line_no;
			putn(&text, line, strlen(line));
			/* keep the line count when several lines were joined */
			for (i = 1; i < nlines; i++) putc_b(&text, '\n');
		}
		line_no += nlines;
		free(line);
	}

	flush_text(&text, text_line);
	if (nconds)
		die("%s: unterminated conditional directive", filename);
	current_file = saved_file;
	return errors ? -1 : 0;
}

void define_builtins(void) {
	time_t now = time(NULL);
	struct tm *tm = localtime(&now);
	char date[32] = "\"??? ?? ????\"", clock[32] = "\"??:??:??\"";

	if (tm) {
		strftime(date, sizeof date, "\"%b %e %Y\"", tm);
		strftime(clock, sizeof clock, "\"%H:%M:%S\"", tm);
	}
	define_macro("__DATE__", date, 0);
	define_macro("__TIME__", clock, 0);
	define_macro("__tenuis", " 1", 0);
	define_macro("__tenuis__", " 1", 0);

	define_macro("__FILE__", "", 0);
	macros[macro_index("__FILE__")].builtin = BUILTIN_FILE;
	define_macro("__LINE__", "", 0);
	macros[macro_index("__LINE__")].builtin = BUILTIN_LINE;
}

int main(int argc, char **argv) {
	FILE *fp = stdin;
	const char *filename = "<stdin>";
	int i, rc, ansi = 0;

	for (i = 1; i < argc; i++) {
		if (strcmp(argv[i], "-I") == 0 && i + 1 < argc) {
			incdirs = xrealloc(incdirs, (nincdirs + 1) * sizeof *incdirs);
			incdirs[nincdirs++] = argv[++i];
		} else if (strncmp(argv[i], "-I", 2) == 0 && argv[i][2]) {
			incdirs = xrealloc(incdirs, (nincdirs + 1) * sizeof *incdirs);
			incdirs[nincdirs++] = argv[i] + 2;
		} else if (strcmp(argv[i], "-ansi") == 0) {
			ansi = 1;
		} else if (argv[i][0] == '-') {
			fprintf(stderr, "usage: cpp [-ansi] [-I dir]... [file]\n");
			return 1;
		} else if (fp == stdin) {
			filename = argv[i];
			fp = fopen(filename, "r");
			if (!fp) { perror(filename); return 1; }
		} else {
			fprintf(stderr, "cpp: only one input file is accepted\n");
			return 1;
		}
	}

	define_builtins();

	if (ansi) {
		/* as if the file began with: #include <ansi.h> (process_include needs a writable string) */
		char inc[] = "<ansi.h>";

		current_file = filename;
		if (process_include(inc, 0) != 0) {
			if (fp != stdin) fclose(fp);
			return 1;
		}
	}

	rc = process_file(fp, filename, 0);
	if (fp != stdin) fclose(fp);
	return rc == 0 ? 0 : 1;
}
