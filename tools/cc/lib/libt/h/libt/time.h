#ifndef __libt_time_h_
#define __libt_time_h_

struct timestruct {
	unsigned word year;
	unsigned word month;
	unsigned word day;

	unsigned word hour;
	unsigned word minute;
	unsigned word second;

	unsigned word weekday;	/* 0 - 6 (mon-sun) */
	unsigned word yearday;	/* 0 - 365 */
};

unsigned dword uepoch (void);
bool uepochtotm (struct timestruct *t, unsigned dword e);
bool tstostr (byte *out, word outsize, struct timestruct *ts);

#include <time/fmtsimple.c>

#endif
