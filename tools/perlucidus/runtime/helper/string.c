#include <libt/string.h>
#include <perlucidus/include.h>

word perlucidus_string_len (struct system *system, const byte *string) {
	if (string == null) return(0);
	return(lenofstr(string));
}

struct object *perlucidus_string_len_obj (struct system *system, struct object *object) {
	struct object *ret = perlucidus_alloc(system, integer, 1);
	if (object == null) perlucidus_fault(system, "perlucidus_string_len_obj", "Object allocation failed!", perlucidus_errcode_allocerr, perlucidus_errclass_fatal);

	if (object->type != string) perlucidus_fault(system, "perlucidus_string_len_obj", "Object is not a string!", perlucidus_errcode_invaluse, perlucidus_errclass_fatal);
	word len = perlucidus_string_len(system, object->data.string);

	bool b = perlucidus_objwrite(object, integer, &len);
	if (!b) perlucidus_fault(system, "perlucidus_string_len_obj", "Object write failed!", perlucidus_errcode_wfail, perlucidus_errclass_fatal);

	return(ret);
}
