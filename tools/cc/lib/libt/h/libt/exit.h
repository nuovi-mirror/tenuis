#ifndef __libt_exit_h_
#define __libt_exit_h_

/* one value handed back to the host application */
struct tresult {
	const byte *data;
	word len;		/* bytes; multi-byte values are big-endian */
};

/* end the program, handing count results to the host. does not return */
void vmexitr (const struct tresult *results, word count);

#endif
