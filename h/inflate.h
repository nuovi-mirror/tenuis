#ifndef h_inflate_
#define h_inflate_

#include <stddef.h>
#include <stdint.h>

enum { F_RAW, F_ZLIB, F_GZIP };

/* matching libsors/reducere.h */
#define Z_OK		0
#define Z_END		1
#define Z_BADDATA	(-2)
#define Z_BADHEADER	(-4)
#define Z_BADCHECK	(-5)
#define Z_BADHANDLE	(-6)
#define Z_NOMEM		(-7)

struct zstream;

/* host buffers; zstream_run advances the pointers and shrinks the lengths */
struct zbuf {
	const uint8_t *in;
	size_t inlen;
	uint8_t *out;
	size_t outlen;
};

/* NULL on a bad format or out of memory */
struct zstream *zstream_new (int format);
/* Z_OK: needs more input or output room, Z_END: done, negative: error */
int zstream_run (struct zstream *s, struct zbuf *io);
void zstream_free (struct zstream *s);

#endif
