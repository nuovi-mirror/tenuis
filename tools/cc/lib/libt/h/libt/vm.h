#ifndef __libt_vm_h_
#define __libt_vm_h_

bool readword (word addr, word *buff);
bool writeword (word addr, word data);
bool fgoto (word addr);
bool readpc (word *buff);
bool vmpush (word data);
bool vmpop (word *buff);
bool vmspawn (word sp, word pc);

/* one-shot timers; see libt/vm/timer.asm. user mode only (the default) */
struct timer_info {
	word id;
	word elapsed;	/* milliseconds */
};

typedef void (*timer_fn)(struct timer_info *info, byte *arg);

/* returns an id (1-16), or 0 on failure. arg is handed to fn untouched and
 * must still be valid when the timer fires */
word timer_init (word ms, timer_fn fn, byte *arg);

#endif
