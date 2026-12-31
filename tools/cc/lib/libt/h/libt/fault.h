#ifndef __libt_fault_h_
#define __libt_fault_h_

#define FABORT 0
#define FRETRY 1
#define FSKIP 2

#define FCMALIN 0
#define FCOOM 1
#define FCDBZ 2
#define FCMBZ 3
#define FCINVINT 4
#define FCINVALR 5
#define FCOINVDWR 6
#define FCOPVIL 7

typedef word (*ffn)(word code, word pc, word mode, word next, word a, word b, word c);

bool fset (word code, ffn fn);
void fnoret (void);

#endif
