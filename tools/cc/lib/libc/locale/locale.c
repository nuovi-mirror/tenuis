#include <limits.h>
#include <string.h>
#include <locale.h>

struct lconv __libc_lconv;

char *setlocale (int c, const char *l) {
	if (c < LC_ALL || c > LC_TIME) return(NULL);
	if (l == NULL || strcmp(l, "") == 0 || strcmp(l, "C") == 0) return("C");
	return(NULL);
}

struct lconv *localeconv (void) {
	struct lconv *l = &__libc_lconv;

	l->decimal_point = ".";
	l->thousands_sep = l->grouping = "";
	l->mon_decimal_point = l->mon_thousands_sep = l->mon_grouping = "";
	l->positive_sign = l->negative_sign = "";
	l->currency_symbol = l->int_curr_symbol = "";

	/* CHAR_MAX means not specified */
	l->frac_digits = l->int_frac_digits = CHAR_MAX;
	l->p_cs_precedes = l->n_cs_precedes = CHAR_MAX;
	l->p_sep_by_space = l->n_sep_by_space = CHAR_MAX;
	l->p_sign_posn = l->n_sign_posn = CHAR_MAX;
	l->int_p_sep_by_space = l->int_n_cs_precedes = CHAR_MAX;
	l->int_p_sep_by_space = l->int_n_sep_by_space = CHAR_MAX;
	l->int_p_sign_posn = l->int_n_sign_posn = CHAR_MAX;

	return(l);
}
