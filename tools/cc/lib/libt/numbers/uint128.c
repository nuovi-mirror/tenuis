#include <libt/numbers.h>

unsigned word uadd128 (uint128 *r, uint128 *a, uint128 *b) {
	return __ubadd(r->w, a->w, b->w, 4);
}

unsigned word usub128 (uint128 *r, uint128 *a, uint128 *b) {
	return __ubsub(r->w, a->w, b->w, 4);
}
