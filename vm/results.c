#include <stdlib.h>
#include "vm.h"
#include "tenuis.h"
#include "results.h"

struct tenuis_results *results_new (void) {
	struct tenuis_results *r = calloc(1, sizeof(*r));
	if (r != NULL) pthread_mutex_init(&r->lock, NULL);
	return r;
}

void results_clear (struct tenuis_results *r) {
	for (size_t i = 0; i < r->count; i++) free(r->data[i]);
	r->count = r->total = 0;
}

void results_free (struct tenuis_results *r) {
	if (r == NULL) return;
	results_clear(r);
	pthread_mutex_destroy(&r->lock);
	free(r);
}

const tenuis_results *tenuis_getresults (const tenuis *vm) {
	return vm == NULL ? NULL : vm->results;
}

size_t tenuis_results_count (const tenuis_results *r) {
	return r == NULL ? 0 : r->count;
}

const void *tenuis_results_get (const tenuis_results *r, size_t i, size_t *len) {
	if (r == NULL || i >= r->count) return NULL;
	if (len != NULL) *len = r->len[i];
	return r->data[i];
}
