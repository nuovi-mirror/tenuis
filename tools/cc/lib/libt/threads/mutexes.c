#include <libt/threads.h>
#include <libt/atomics.h>

bool mutex_init (struct mutex *m) {
	if (m == null) return(false);
	m->taken = 0;
	return(true);
}

bool mutex_free (struct mutex *m) { return(true); }

void mutex_lock (struct mutex *m) { while (atomic_xchg(&m->taken, 1) != 0) ; }
bool mutex_trylock (struct mutex *m) { return(atomic_xchg(&m->taken, 1) == 0); }
void mutex_unlock (struct mutex *m) { atomic_store(&m->taken, 0); }
