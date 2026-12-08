#ifndef h_cpp_
#define h_cpp_

#define MAX_INCLUDE_DEPTH 64

enum { 
	BUILTIN_NONE, 
	BUILTIN_FILE, 
	BUILTIN_LINE 
};

enum { 
	T_IDENT, 
	T_NUMBER, 
	T_QUOTED, 
	T_PUNCT, 
	T_PLACEMARKER, 
	T_EOF 
};

struct Macro {
    char *name;
    char **params;
    int nparams, funclike, variadic;
    int builtin; /* BUILTIN_*, for values that depend on where they are used */
    struct Token *body;
};

struct Cond {
    int parent_active;
    int condition;
    int seen_else;
};


struct Hide {
	const char *name;
	struct Hide *next;
};

struct Token {
	int kind, line;
	char *ws, *text;
	struct Hide *hide;
	struct Token *next;
};

struct Expr {
	const char *p;
	const char *error;
};

struct List {
	struct Token *head, *tail;
};
	
static const char *puncts[] = {
	"...", "<<=", ">>=", "##", "->", "++", "--", "<<", ">>", "<=", ">=",
	"==", "!=", "&&", "||", "+=", "-=", "*=", "/=", "%=", "&=", "^=", "|="
};

struct Macro *macros;
unsigned long nmacros;
char **incdirs;
unsigned long nincdirs;
const char *current_file;
int errors;

struct stat *once;
unsigned long nonce;

int process_file (FILE *fp, const char *filename, int depth);
struct Token *expand_tokens (struct Token *in, int top, int *owed);
long long expr_ternary(struct Expr *e, int live);

#endif
