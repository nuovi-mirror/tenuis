#ifndef tenuis_results_h_
#define tenuis_results_h_

#include <stddef.h>
#include <pthread.h>

#define VMMAXRESULTS 1024
#define VMMAXRESULTBYTES (16u << 20)

/* private to the VM; hosts use the accessors in tenuis.h */
struct tenuis_results {
	pthread_mutex_t lock;
	size_t count, total;
	unsigned char *data[VMMAXRESULTS];
	size_t len[VMMAXRESULTS];
};

struct tenuis_results *results_new (void);
void results_clear (struct tenuis_results *r);
void results_free (struct tenuis_results *r);

#endif
