#ifndef __libsonus_flac_h_
#define __libsonus_flac_h_

#include <libsonus/wav.h>

/* stereo, 16 bit at 44100 Hz, or 24 bit at 48000 or 96000 Hz, as wav.h takes */

#define FLAC_MAXBLOCK 16384	/* samples per channel in one frame */
#define FLAC_BUFSIZE 131072	/* holds the largest such frame */

/* large (about 260 KiB): make it global or allocate it */
struct flactowav {
	word state;
	word fmt;		/* AFMT_ once known, else 0 */
	word left;		/* samples left; -1 unknown */
	word last;		/* in the last metadata block */
	word want;		/* bytes left in this metadata part */
	word fill;		/* bytes in hold or buf */
	word start;		/* of the next frame in buf */
	word hsent;		/* bytes of header written */
	word bs;		/* samples in the decoded frame */
	word pos;		/* samples of it packed */
	word outfill;		/* bytes in out */
	word outsent;		/* bytes of out written */
	word bit;		/* bit position in buf */
	word end;		/* of the input in buf, in bits */
	bool more;		/* the frame ran off the end of buf */
	bool bad;		/* the frame is invalid */
	word crc8[256];
	word crc16[256];
	word pcm[32768];	/* left, then right */
	byte header[44];
	byte hold[34];
	byte out[6];
	byte buf[FLAC_BUFSIZE];
};

void flactowav_init (struct flactowav *s);
bool, word, word flactowav_push (struct flactowav *s, byte *src, word srcsize, byte *dst, word dstsize);
bool, word flactowav_flush (struct flactowav *s, byte *dst, word dstsize);

#include <flac/flac.c>

#endif
