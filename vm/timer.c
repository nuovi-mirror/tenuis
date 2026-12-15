#include <string.h>
#include <time.h>
#include "timer.h"

uint64_t timer_now (void) {
	struct timespec t;
	clock_gettime(CLOCK_MONOTONIC, &t);
	return (uint64_t)t.tv_sec * 1000u + (uint64_t)t.tv_nsec / 1000000u;
}

static struct timer *find (struct timers *t, uint32_t id) {
	for (int i = 0; i < VMNTIMERS; i++)
		if (t->slot[i].state != TIMER_FREE && t->slot[i].id == id)
			return &t->slot[i];
	return NULL;
}

static struct timer *earliest (struct timers *t) {
	struct timer *best = NULL;
	for (int i = 0; i < VMNTIMERS; i++) {
		struct timer *s = &t->slot[i];
		if (s->state != TIMER_RUNNING) continue;
		if (best == NULL || s->deadline < best->deadline) best = s;
	}
	return best;
}

/* call after any change to the slots */
static void refresh (struct timers *t) {
	struct timer *s = earliest(t);
	t->next = s ? s->deadline : TIMER_NEVER;
}

void timers_init (struct timers *t) {
	memset(t->slot, 0, sizeof(t->slot));
	t->next = TIMER_NEVER;
	t->countdown = 1;
}

int timer_start (struct timers *t, uint32_t id, uint64_t duration, uint32_t handler,
		unsigned int mode, uint64_t now) {
	struct timer *s = find(t, id);
	for (int i = 0; s == NULL && i < VMNTIMERS; i++)
		if (t->slot[i].state == TIMER_FREE) s = &t->slot[i];
	if (s == NULL) return -1;

	*s = (struct timer){
		.start = now,
		.deadline = now + duration,
		.id = id,
		.handler = handler,
		.mode = mode,
		.state = TIMER_RUNNING
	};
	refresh(t);
	return 0;
}

int timer_stop (struct timers *t, uint32_t id) {
	struct timer *s = find(t, id);
	if (s == NULL) return -1;
	s->state = TIMER_FREE;
	refresh(t);
	return 0;
}

int timer_pause (struct timers *t, uint32_t id, uint64_t now) {
	struct timer *s = find(t, id);
	if (s == NULL || s->state != TIMER_RUNNING) return -1;
	s->paused_at = now;
	s->state = TIMER_PAUSED;
	refresh(t);
	return 0;
}

int timer_unpause (struct timers *t, uint32_t id, uint64_t now) {
	struct timer *s = find(t, id);
	if (s == NULL || s->state != TIMER_PAUSED) return -1;
	uint64_t gap = now - s->paused_at;
	s->deadline += gap;
	s->paused_total += gap;
	s->state = TIMER_RUNNING;
	refresh(t);
	return 0;
}

int timer_expire (struct timers *t, unsigned int mode, uint64_t now, struct timer_event *ev) {
	struct timer *s = NULL;
	for (int i = 0; i < VMNTIMERS; i++) {
		struct timer *c = &t->slot[i];
		if (c->state != TIMER_RUNNING || c->deadline > now) continue;
		if (c->mode != 0 && c->mode != mode) continue;	/* user timers stay in user mode */
		if (s == NULL || c->deadline < s->deadline) s = c;
	}
	if (s == NULL) return 0;

	ev->id = s->id;
	ev->handler = s->handler;
	ev->mode = s->mode;
	ev->elapsed = now - s->start - s->paused_total;
	s->state = TIMER_FREE;
	refresh(t);
	return 1;
}
