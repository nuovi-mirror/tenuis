#ifndef __libt_vm_h_
#define __libt_vm_h_

bool readword (word addr, word *buff);
bool writeword (word addr, word data);
bool fgoto (word addr);

#endif
