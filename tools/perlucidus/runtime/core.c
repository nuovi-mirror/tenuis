#include <libt/allocators/thalloc.h>
#include <libt/memory.h>
#include <libt/string.h>
#include <perlucidus/include.h>

struct object *perlucidus_lookupobj (struct system *system, word id) {
	if (system == null) return(null);
	if (system->objects == null) return(null);

	for (word i = 0; i < system->objc; i++)
		if (system->objects[i]->id == id) return(system->objects[i]);

	return(null);
}

struct object *perlucidus_alloc (struct system *system, enum objtype type, word size) {
	if (system == null) return(null);
	if (size == 0 && type != reference) return(null);
	if (system->objc >= system->objcap + 1) return(null);
	word words = align(size);

	struct object *object = (struct object *)thalloc_alloc(align(sizeof(struct object)));
	if (object == null) return(null);

	system->mid++;
	object->id = system->mid;
	object->references = 1;
	object->type = type;
	object->size = size;

	switch (type) {
		case integer:
			object->data.integer = 0;
			object->size = 4; /* 4 bytes, 1 word */
			break;

		case string:
			object->data.string = (byte *)thalloc_alloc(align(size));
			if (object->data.string == null) return(null);
			object->data.string[0] = '\0';
			object->size = size;
			break;

		case reference:
			object->data.reference = null;
			object->size = 0; /* pointers are sizeless */
			break;

		default: /* invalid object type */
			thalloc_free((word *)object);
			return(null);
			break;
	}

	system->objects[system->objc] = object;
	system->objc++;

	return(object);
}

struct object *perlucidus_follow (struct system *system, struct object *object) {
	if (system == null || object == null) perlucidus_fault(system, "perlucidus_follow", "Invalid usage!", perlucidus_errcode_invaluse, perlucidus_errclass_fatal);
	struct object *target = object;

	while (true) {
		if (target->type == reference) target = target->data.reference;
		if (target->type != reference) break;
	}

	return(target);
}

struct object *perlucidus_objconv (struct system *system, struct object *src, enum objtype type) {
	if (src == null) return(null);
	struct object *target = src;
	byte buff[128];

	while (true) {
		if (target->type == reference) target = target->data.reference;
		if (target->type != reference) break;
	}

	struct object *new = perlucidus_alloc(system, type, 1);
	if (new == null) return(null);

	if (target->type == type)
		if (!perlucidus_objcpy(system, target, new))
			return(null);

	if (target->type == integer && type == string) {
		word sz = perlucidus_convert_integer_to_string(system, target->data.integer, buff, 128);
		if (sz == 0) return(null);

		byte *data = (byte *)thalloc_alloc(align(sz));
		copymemb(buff, data, sz);
		bool b = perlucidus_objwrite(new, string, data);
		if (!b) return(null);
		return(new);
	}

	if (target->type == string && type == integer) {
		word data = perlucidus_convert_string_to_integer(system, target->data.string);
		perlucidus_objwrite(new, integer, &data);
		return(new);
	}

	return(null);
}

bool perlucidus_objcpy (struct system *system, struct object *src, struct object *dst) {
	if (src == null || dst == null) return(false);

	word id = dst->id;
	if (src->type == string) copymemb((const byte *)src->data.string, (byte *)dst->data.string, src->size);

	copymemb((const byte *)src, (byte *)dst, sizeof(struct object));
	dst->id = id;
	return(true);
}

bool perlucidus_free (struct object *object) {
	if (object == null) return(false);
	union objdata target;

	switch (object->type) {
		case reference:
			target = object->data;
			if (target.reference != null) perlucidus_refdec(target.reference);
			break;

		case string:
			thalloc_free((word *)object->data.string);
			break;

		default: break;
	}

	thalloc_free((word *)object);
	return(true);
}

bool perlucidus_refinc (struct object *object) {
	if (object == null) return(false);
	object->references++;
	return(true);
}

bool perlucidus_refdec (struct object *object) {
	if (object == null) return(false);
	if (object->references < 2) object->references = 1;
	object->references--;
	return(true);
}

bool perlucidus_sweep (struct system *system) {
	if (system == null) return(false);
	if (system->objects == null) return(false);

	word i, freed;
	do {
		freed = 0;
		i = 0;
		while (i < system->objc) {
			if (system->objects[i]->references == 0) {
				perlucidus_freefancy(system, system->objects[i]->id);
				freed++;
			} else i++;
		}
	} while (freed > 0);

	return(true);
}

bool perlucidus_freefancy (struct system *system, word id) {
	if (system == null) return(false);
	if (system->objects == null) return(false);

	for (word i = 0; i < system->objc; i++) {
		struct object *object = system->objects[i];
		if (object->id != id) continue;

		if (object->references != 0) return(false);
		perlucidus_free(object);

		for (word j = i; j < system->objc - 1; j++)
			system->objects[j] = system->objects[j + 1];

		system->objc--;
		system->objects[system->objc] = null;
		return(true);
	}

	return(false);
}

bool perlucidus_objwrite (struct object *object, enum objtype type, void *data) {
	if (object == null) return(false);
	if (data == null) return(false);
	if (object->type != type && object->type != reference) return(false);

	struct object *target = object;
	word t0, t1, t2;

	/* initialize a reference */
	if (type == reference) {
		object->data.reference = (struct object *)data;
		perlucidus_refinc(data);
		return(true);
	}

	/* write through a reference */
	while (true) {
		if (target->type == reference) target = target->data.reference;
		if (target->type != reference) break;
	}

	switch (type) {
		case integer:
			target->data.integer = *(word *)data;
			break;

		case string:
			t0 = lenofstr((byte *)data) + 1;
			if (t0 > target->size) {
				thalloc_free((word *)target->data.string);
				target->data.string = (byte *)thalloc_alloc(align(t0));
			}

			copystr(data, target->data.string);
			break;

		default: return(false); break;
	}

	return(true);
}

bool perlucidus_objread (struct object *object, enum objtype type, void *result) {
	if (object == null) return(false);
	if (result == null) return(false);
	if (object->type != type && object->type != reference) return(false);

	struct object *target = object;
	while (true) {
		if (target->type == reference) target = target->data.reference;
		if (target->type != reference) break;
	}

	switch(type) {
		case integer:
			*(word *)result = target->data.integer;
			break;

		case string:
			copystr((const byte *)target->data.string, (byte *)result);
			break;

		default: return(false); break;
	}

	return(true);
}
