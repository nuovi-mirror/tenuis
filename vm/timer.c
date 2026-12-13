#include <time.h>
#include <string.h>
#include "vm.h"
#include "timer.h"

static inline dword ms (void) {
	struct timespec t;
	clock_gettime(CLOCK_MONOTONIC, &t);
	return (dword)t.tv_sec * 1000UL + (dword)t.tv_nsec / 1000000UL;
}

void timer_init (struct timer *timer) {
	if (timer == NULL) return;
	memset(timer, 0, sizeof(struct timer));

	timer->paused = false;
	timer->waspaused = false;
	timer->off = true;

	return;
}

void timer_start (struct timer *timer) {
	if (timer == NULL) return;
	timer->off = false;
	timer->start = ms();
	return;
}

void timer_stop (struct timer *timer) {
	if (timer == NULL) return;
	timer->off = true;
	timer->paused = false;
	timer->end = ms();
	return;
}

void timer_restart (struct timer *timer) {
	if (timer == NULL) return;
	timer_stop(timer);
	timer_init(timer);
	timer_start(timer);
	return;
}

void timer_pause (struct timer *timer) {
	if (timer == NULL) return;
	timer->paused = true;
	timer->waspaused = true;
	timer->last = ms();
	return;
}

void timer_unpause (struct timer *timer) {
	if (timer == NULL) return;
	timer->paused = false;
	timer_update(timer);
	return;
}
	
void timer_update (struct timer *timer) {
	if (timer == NULL) return;
	dword start, now;

	now = ms();
	timer->run = now - timer->start;

	if (timer->waspaused == true) start = timer->last;
	else start = timer->start;

	timer->diff = now - start;
	return;
}
