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

void perlucidus_fault (struct system *system, const char *funcname, const char *msg, word class, word err) {
	byte buff[32];
	perlucidus_stdio_print(system, "Error ");
	perlucidus_convert_integer_to_string(system, err, &buff[0], 32);
	perlucidus_stdio_print(system, buff);
	perlucidus_stdio_print(system, ", class ");
	perlucidus_convert_integer_to_string(system, class, &buff[0], 32);
	perlucidus_stdio_print(system, buff);
	perlucidus_stdio_print(system, " from function ");
	perlucidus_stdio_print(system, funcname);
	perlucidus_stdio_print(system, ": ");
	perlucidus_stdio_print(system, msg);
	perlucidus_stdio_print(system, "\n");

	if (class == perlucidus_errclass_fatal) {
		perlucidus_stdio_print(system, "Shutting down...\n");
		perlucidus_shutdown(system);
	}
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
		perlucidus_stdio_print(system, "Startup sequence failed!\n");
		perlucidus_shutdown(system);
	}

	int ret = perlucidus_main(system);
	perlucidus_shutdown(system);
}
