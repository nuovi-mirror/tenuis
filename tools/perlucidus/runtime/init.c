#include <libt/allocators/thalloc.h>
#include <libt/error.h>
#include <perlucidus/runtime.h>

int main(int argc, char **argv) {
	return(perlucidus_start(argc, argv));
}

struct system *perlucidus_init (word mobjc) {
	if (mobjc == 0) return(null);

	struct system *system = (struct system *)thalloc_alloc(align(sizeof(struct system)));
	if (system == null) return(null);

	system->objects = (struct object **)thalloc_alloc(align(mobjc * sizeof(struct object *)));
	if (system->objects == null) { thalloc_free((word *)system); return(null); }

	system->objcap = mobjc - 1;
	system->objc = 0;
	system->mid = 0;

	return(system);
}

void perlucidus_shutdown (struct system *system) {
	if (system != null) {
		if (system->objects != null) thalloc_free((word *)system->objects);
		thalloc_free((word *)system);
	}

	vmhalt();
}

/* public entry point */
int perlucidus_start (int argc, char **argv) {
	struct system *system = perlucidus_init(__perlucidus_config_maxobjs);
	if (system == null) {
		perlucidus_stdio_print("Startup sequence failed!\n");
		perlucidus_shutdown(system);
	}

	int ret = perlucidus_main(system);
	perlucidus_shutdown(system);
}
