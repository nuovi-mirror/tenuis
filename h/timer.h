#ifndef timers_h_
#define timers_h_

#include "vm.h"
#include <stdbool.h>

struct timer {
	dword start;		/* timestamp it was started */
	dword end;		/* timespamp it was ended */
	dword curr;		/* current time */
	dword last;		/* time it was paused last */
	dword diff;		/* diff between last paused and curr */
	dword run;		/* how long it has been running for */
	bool paused;		/* is paused? */
	bool waspaused;		/* was ever paused */
	bool off;		/* is off? */
};

void timer_init (struct timer *timer);

void timer_pause (struct timer *timer);
void timer_unpause (struct timer *timer);
void timer_update(struct timer *timer);

void timer_start (struct timer *timer);
void timer_stop (struct timer *timer);
void timer_restart (struct timer *timer);

#endif
