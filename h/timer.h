#ifndef timers_h_
#define timers_h_

#include <stdint.h>

#define VMNTIMERS 16
#define TIMER_NEVER UINT64_MAX
#define TIMER_POLL 256	/* backward jumps between clock reads */

enum timer_state {
	TIMER_FREE = 0,
	TIMER_RUNNING,
	TIMER_PAUSED
};

/* all times are in milliseconds, from timer_now() */
struct timer {
	uint64_t start;		/* when it was started */
	uint64_t deadline;	/* when it fires, if running */
	uint64_t paused_at;	/* when it was paused, if paused */
	uint64_t paused_total;	/* time spent in earlier pauses */
	uint32_t id;		/* chosen by the program */
	uint32_t handler;	/* address to jump to */
	unsigned int mode;	/* vm->user when started. a staff timer fires in any mode and its
			 * handler runs in staff mode; a user timer only fires in user mode */
	enum timer_state state;
};

struct timers {
	struct timer slot[VMNTIMERS];
	uint64_t next;		/* earliest running deadline, or TIMER_NEVER */
	unsigned int countdown;	/* backward jumps left until the next clock read */
};

/* what the interpreter needs to enter a handler */
struct timer_event {
	uint32_t id;
	uint32_t handler;
	uint64_t elapsed;	/* excludes paused time */
	unsigned int mode;	/* mode the handler runs in: the mode the timer was started in */
};

uint64_t timer_now (void);
void timers_init (struct timers *t);

/* return 0 on success, -1 if there is no free slot or no such timer.
 * starting an id which is already in use replaces that timer */
int timer_start (struct timers *t, uint32_t id, uint64_t duration, uint32_t handler,
		unsigned int mode, uint64_t now);
int timer_stop (struct timers *t, uint32_t id);
int timer_pause (struct timers *t, uint32_t id, uint64_t now);
int timer_unpause (struct timers *t, uint32_t id, uint64_t now);

/* take the earliest expired timer that may fire in this mode and free its slot.
 * a timer started in staff mode (0) may fire in any mode; one started in user
 * mode may only fire in user mode. returns 1 if there was one */
int timer_expire (struct timers *t, unsigned int mode, uint64_t now, struct timer_event *ev);

#endif
