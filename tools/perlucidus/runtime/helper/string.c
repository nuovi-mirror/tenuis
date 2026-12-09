#include <libt/string.h>
#include <perlucidus/include.h>

word perlucidus_string_len (struct system *system, const byte *string) {
	if (string == null) return(0);
	return(lenofstr(string));
}

struct object *perlucidus_string_len_obj (struct system *system, struct object *string) {
/* XXX finish this
	struct object *ret = perlucidus_alloc(system, integer, 1);
	if (object == null) perlucidus_fault(system, "perlucidus_string_len_obj", "Object allocation failed!", perludicus_errcode_allocerr, perlucidus_errclass_fatal);

	

	bool b = perlucidus_objwrite(object, integer, len);
	if (!b) perlucidus_fault(system, "perlucidus_string_len_obj", "Object write failed!", perlucidus_errcode_wfail, perlucidus_errclass_fatal);
*/
}
