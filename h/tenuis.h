#ifndef tenuis_h_
#define tenuis_h_

/* the public API */

#include "vm.h"

#define TENUIS_ERRCODE_NOERR 0
#define TENUIS_ERRCODE_INVALUSE 1
#define TENUIS_ERRCODE_INTERNAL 2

typedef struct vm tenuis;

typedef interrupt_handler tenuis_interrupt;

int tenuis_init (struct vm *vm, const char *program, unsigned long long programsize);
int tenuis_start (struct vm *vm);
int tenuis_destroy (struct vm *vm);
int tenuis_intadd (struct vm *vm, int interrupt, tenuis_interrupt function);
int tenuis_intdel (struct vm *vm, int interrupt);
int tenuis_initadd_default (struct vm *vm);

#endif
