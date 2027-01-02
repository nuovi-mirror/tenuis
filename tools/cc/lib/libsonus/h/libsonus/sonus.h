#ifndef __libsonus_sonus_h_
#define __libsonus_sonus_h_

#define SONUS_RATE 48000
#define SONUS_CHANNELS 2

bool, word sonus_push (word *buff, word size);
bool, word sonus_drain (void);
bool, word sonus (word *buff, word size);

#include <play/sonus.c>

#endif
