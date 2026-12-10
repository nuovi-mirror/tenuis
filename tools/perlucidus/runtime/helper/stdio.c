#include <libt/stdio.h>
#include <perlucidus/include.h>

word perlucidus_stdio_print (struct system *system, const byte *msg) {
	if (msg == null || system == null) perlucidus_fault(system, "perlucidus_stdio_print", "Invalid usage!", perlucidus_errcode_invaluse, perlucidus_errclass_fatal);
	word len = perlucidus_string_len(system, msg);
	return(iowrite(tstdout, msg, len));
}

struct object *perlucidus_stdio_print_obj (struct system *system, struct object *object) {
	struct object *ret = perlucidus_alloc(system, integer, 1);
	if (ret == null) perlucidus_fault(system, "perlucidus_stdio_print_obj", "Allocation failed!", perlucidus_errcode_allocerr, perlucidus_errclass_fatal);

	struct object *target = perlucidus_follow(system, object);
	if (object == null) perlucidus_fault(system, "perlucidus_stdio_print_obj", "Reference follow failed!", perlucidus_errcode_followfail, perlucidus_errclass_fatal);

	word len = perlucidus_stdio_print(system, target->data.string);
	bool w = perlucidus_objwrite(ret, integer, &len);
	if (!w) perlucidus_fault(system, "perlucidus_stdio_print_obj", "Object write failed!", perlucidus_errcode_wfail, perlucidus_errclass_fatal);

	return(ret);
}
