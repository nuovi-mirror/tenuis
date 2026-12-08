#ifndef __h_perlucidus_init_
#define __h_perlucidus_init_

#include <perlucidus/include.h>

struct system *perlucidus_init (word mobjc);
void perlucidus_shutdown (struct system *system);
int perlucidus_start (int argc, char **argv); /* public entry */

int perlucidus_main (struct system *system); /* called by _start */

#include "runtime/init.c"

#endif
