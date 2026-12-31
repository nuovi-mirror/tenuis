#include <libt/time.h>
#include <libt/string.h>
#include <libt/numbers.h>

const word __md[] = { 
	31, 28, 31, 30, 31, 30, 
	31, 31, 30, 31, 30, 31
};

const byte *__dw[] = {
	"Monday", "Tuesday", "Wednesday", 
	"Thursday", "Friday", "Saturady", "Sunday"
};

const byte *__my[] = {
	"January", "Febuary", "March", "April", "May", 
	"June", "July", "August", "September", "October",
	"November", "December"
};

bool __isly (unsigned word year) { return((bool)(year % 4 == 0) && ((year % 100 != 0) || (year % 400 == 0))); }

bool uepochtotm (struct timestruct *tm, unsigned dword e) {
	if (!tm) return(false);

	unsigned dword days = e / 86400;
	unsigned dword rem = e % 86400;

	/* time */
	tm->hour = rem / 3600;
	tm->minute = (rem % 3600) / 60;
	tm->second = rem % 60;

	/* weekday */
	tm->weekday = (days + 3) % 7;

	/* year */
	unsigned dword year = 1970;

	while (true) {
		unsigned word ylen = __isly(year) ? 366 : 365;
		if (days < ylen) break;

		days -= ylen;
		year++;
	}

	tm->year = year;

	/* month and day */
	unsigned word month = 0;

	while (month < 11) {
		unsigned word l = __md[month];
		if (month == 1 && __isly(year)) l++;
		if (days < l) break;

		days -= l;
		month++;
	}

	tm->month = month + 1;
	tm->day = days + 1;

	return(true);
}

bool tstostr (byte *out, word outsize, struct timestruct *ts) {
	if (!out) return(false);
	if (!ts) return(false);

	byte buff[128];
	byte hour[6];
	byte apm[6];
	word x;

	hour[0] = '\0';
	buff[0] = '\0';
	out[0] = '\0';
	apm[0] = '\0';

	appendstr(out, __dw[ts->weekday]);
	appendstr(out, ", ");

	appendstr(out, __my[ts->month - 1]);
	appendstr(out, " ");

	wordtostr(buff, 128, ts->day);
	appendstr(out, buff);
	appendstr(out, ", ");

	wordtostr(buff, 128, ts->year);
	appendstr(out, buff);
	appendstr(out, "; ");

	word h = ts->hour % 12;
	if (h == 0) h = 12;

	wordtostr(hour, 6, h);

	if (ts->hour >= 12) appendstr(apm, "PM");
	else appendstr(apm, "AM");

	appendstr(out, hour);
	appendstr(out, ":");

	_, x = wordtostr(buff, 128, ts->minute);
	if (x == 1) appendstr(out, "0");

	appendstr(out, buff);
	appendstr(out, ":");

	_, x = wordtostr(buff, 128, ts->second);
	if (x == 1) appendstr(out, "0");
	appendstr(out, buff);
	appendstr(out, " ");

	appendstr(out, apm);

	return(true);
}
