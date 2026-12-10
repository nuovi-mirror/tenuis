#ifndef __h_perlucidus_runtime_
#define __h_perlucidus_runtime_

enum objtype {
	integer,
	reference,
	string
};

union objdata {
	word integer;
	struct object *reference;
	byte *string;
};

struct object {
	word id;		/* object id */
	word references;	/* number of current references to it */
	word size;		/* object size in bytes */
	enum objtype type;	/* type of data */
	union objdata data;	/* the object data */
	
};

struct system {
	struct object **objects;	/* all valid objects */
	word objc;			/* number of objects */
	word objcap;			/* max num of objects */
	word mid;			/* base to make a new object id */
};

struct object *perlucidus_lookupobj (struct system *system, word id);
struct object *perlucidus_alloc (struct system *system, enum objtype type, word size);
struct object *perlucidus_follow (struct system *system, struct object *object);
bool perlucidus_objread (struct object *object, enum objtype type, void *result);
bool perlucidus_objwrite (struct object *object, enum objtype type, void *value);
bool perlucidus_objcpy (struct system *system, struct object *src, struct object *dst);
bool perlucidus_free (struct object *object);
bool perlucidus_refinc (struct object *object);
bool perlucidus_refdec (struct object *object);
bool perlucidus_sweep (struct system *system);
bool perlucidus_freefancy (struct system *system, word id);

#endif
