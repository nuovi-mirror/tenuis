#ifndef __libsonus_sonus_h_
#define __libsonus_sonus_h_

/* samples are signed 32 bit words, interleaved stereo (left, right) */
#define SONUS_RATE 48000
#define SONUS_CHANNELS 2

/* play size words from buff, returning once they have played. gives
 * true and the length played in whole milliseconds, or false and 0.
 * size must be even. needs a VM built with -DAUDIO */
bool, word sonus (word *buff, word size);

#include <play/sonus.c>

#endif
