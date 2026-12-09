#ifndef __libc_setjmp_h_
#define __libc_setjmp_h_

/* Limitations:
 * Cannot be called inside of a recursive function
 * Cannot be called to go across a thread
 */

struct __jmp_buf {
	word ra;		/* return address */
	word sp;		/* stack pointer */
};

/* unlike ISO C this is not an array: pass &env */
typedef struct __jmp_buf jmp_buf;

word setjmp (jmp_buf *env);
void longjmp (jmp_buf *env, word val);

#endif
