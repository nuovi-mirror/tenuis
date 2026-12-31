#include <libt/time.h>
#include <libt/numbers.h>
#include <libt/stdio.h>

#define BUFFSIZE 128

void main (void) {
	byte local_str[BUFFSIZE];
	byte utc_str[BUFFSIZE];

	struct timestruct local_tm;
	struct timestruct utc_tm;

	unsigned dword local_unix;
	unsigned dword utc_unix;

	/* UNIX epoch */
	utc_unix = uepoch(TFMT_UEPOCH_ABSOLUTE);
	uepochtotm(&utc_tm, utc_unix);
	tstostr(utc_str, sizeof(utc_unix), &utc_tm);

	/* UNIX epoch, offset by local timezone */
	local_unix = uepoch(TFMT_UEPOCH_LOCALTIME);
	uepochtotm(&local_tm, local_unix);
	tstostr(local_str, sizeof(local_unix), &local_tm);

	print(tstdout, "Local time: ");
	print(tstdout, local_str);
	print(tstdout, "\n");

	print(tstdout, "UTC       : ");
	print(tstdout, utc_str);
	print(tstdout, "\n");

	return;
}
