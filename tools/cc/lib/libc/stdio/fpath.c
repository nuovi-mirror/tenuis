#include <libt/vfs.h>
#include <libt/string.h>

/* absolute paths go to %real, relative ones to %curr; out needs len + 8 */
void fvpath (const char *path, byte *out) {
	if (path[0] == '/') copystr("%real", out);
	else copystr("%curr/", out);
	appendstr(out, path);
}
