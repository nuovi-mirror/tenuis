#include <libt/stdio.h>
#include <string.h>
#include <stdio.h>

FILE __stdin = { 0, 0, 0, 0, 1, tstdin };
FILE __stdout = { 0, 0, 0, 0, 1, tstdout };
FILE __stderr = { 0, 0, 0, 0, 1, tstderr };

/* the stream a path names, or -1 if it is an ordinary path */
word fstreamname (const char *path) {
	if (strcmp(path, "/dev/stdin") == 0) return(tstdin);
	if (strcmp(path, "/dev/stdout") == 0) return(tstdout);
	if (strcmp(path, "/dev/stderr") == 0) return(tstderr);
	return(-1);
}
