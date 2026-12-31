#ifndef h_vm_
#define h_vm_

#include <stdint.h>
#include <setjmp.h>
#include <stdio.h>
#include "timer.h"

/* general stuff */
#undef NULL
#undef TRUE
#undef FALSE
#undef true
#undef false

#define NULL ((void *)0)
#define TRUE 1
#define FALSE 0
#define true TRUE
#define false FALSE

#define vmstdin stdin
#define vmstdout stdout
#define vmstderr stderr

/* header info */
#define VMMAGIC 0x564D4243u
#define VMVERSION 1u
#define VMHEADERWORDS 16u

/* errors */
#define VMERRFATAL 0

/* error codes */
#define VMERRNOERR 0
#define VMERRCODEMALFORMEDINPUT 1
#define VMERRCODEHEAPOVERRUN 2
#define VMERRCODEDIVZERO 3
#define VMERRCODEMODZERO 4
#define VMERRCODEINVALINT 5
#define VMERRCODEINVALREG 6
#define VMERRCODEINVALDREG 7
#define VMERRCODEMEMPERM 8
#define VMERRCODEINTERNAL 9
#define VMERRCODEEXECFAIL 10

/* per-word memory permissions, see memmodrrr */
#define VMPERM_R 1u
#define VMPERM_W 2u
#define VMPERM_X 4u
#define VMPERM_S 8u		/* staff memory: only touched in staff mode */
#define VMNPERMS 4		/* R, W, X, S bitmaps */
#define VMNDREGS 16		/* 64-bit (double word) registers: d0 - d15 */
#define VMNINTERRUPTS 256	/* entries in the interrupt table */
#define VMNFAULTS 8		/* entries in a fault vector table */
#define VMNFINFO 8		/* fault info numbers, per fault */

/* info 1 of a malformed input fault */
#define VMBADOTHER	0
#define VMBADOPCODE	1	/* not an opcode */
#define VMBADMODE	2	/* not allowed in user mode */
#define VMBADCONTEXT	3	/* only valid inside a handler */
#define VMBADMEMMAP	4	/* memory map full, bad or unsaved ID */
#define VMBADNOMEM	5	/* the host is out of memory */

/* info 2 of an invalid interrupt fault */
#define VMINTRANGE	1
#define VMINTNONE	2
#define VMINTDENIED	3

/* info 2 of an invalid register fault */
#define VMREGNONE	1
#define VMREGLOCKED	2
#define VMREGBADRANGE	3
#define VMNMEMMAPS 16		/* saved memory maps: IDs 0 - 15 */
#define VMMEMMAPEXTENTS 256	/* extents in one memory map */

typedef uint8_t byte;		/* byte */
typedef int8_t sbyte;		/* signed byte */
typedef uint16_t hword;		/* half word */
typedef int16_t shword;		/* signed half word */
typedef uint32_t word;		/* word */
typedef int32_t sword;		/* signed word */
typedef uint64_t dword;		/* double word */
typedef int64_t sdword;		/* signed double word */

struct vm;
struct vfs;
struct file;
typedef void (*opcode_handler)(struct vm *);
typedef void (*interrupt_handler)(struct vm *);
typedef const char *(*vfs_resolver)(struct vfs *, struct file *);

struct mmext {
	word v;
	word p;
	word n;
};

struct memmap {
	unsigned int n;			/* extents in use */
	unsigned int cap;		/* extents allocated */
	unsigned int hint;		/* extent that hit last; below n whenever n is not 0 */
	struct mmext *ext;
};

struct mmstate {
	struct memmap cur;
	struct memmap *saved[VMNMEMMAPS];
};

struct vm {
	/* runtime error state */
	unsigned int error;
	unsigned int errcode;
	const char *errmsg;
	unsigned int halted;
	unsigned int inerr;

	/* interrupts */
	interrupt_handler *interrupts;
	dword *intdeny;			/* one bit per interrupt: set = user mode may not call it. shared by threads */
	struct inflate_table *inflate;	/* open inflate streams, shared by threads */

	/* program arguments, owned by the host */
	word nargs;
	const char *const *args;

	/* values handed back to the host, shared by threads */
	struct tenuis_results *results;

	/* vfs */
	struct vfs *vfs;

	/* multithredding */
	unsigned int multi;
	unsigned int kill;

	/* data */
	word registers[64];
	dword dregisters[VMNDREGS];	/* 64-bit registers, d0 - d15 */
	word *heap;  			/* word-addressed heap */
	unsigned long heapsize;
	dword *perms[VMNPERMS];		/* R, W, X, S bitmaps, one bit per heap word, shared by threads */
	dword *uperms[3];		/* user view of R, W, X: the raw map with staff words masked out */
	dword *view[VMNPERMS];		/* maps the current mode checks: raw in staff mode, uperms in user mode */
	struct mmstate mm;		/* virtual to physical address map, private to each thread */
	unsigned short reglim;		/* register numbers >= this fault: 64 normally, 0xFFFF with UNSAFE_REGS */
	dword regmask;			/* which of r0-r63 are legal operands in the current mode, one bit each */
	unsigned long codesize;
	unsigned long datasize;
	word pc;
	word ipc;		/* pc of the instruction being executed */

	/* faults and such */
	unsigned int infault;
	word finfo[VMNFINFO];	/* details of the fault being handled, read by finfo */
	word fpend[3];		/* info 1 - 3, set by whatever raises the fault */
	unsigned int user;	/* 1 in user mode, 0 in staff mode (the default) */
	unsigned int fmode;	/* mode to return to on iret; saved when a fault is taken */
	unsigned int intimer;	/* in a staff timer handler that interrupted user mode; tret goes back */
	unsigned int tmode;	/* mode to return to on tret; saved when such a timer fires */
	unsigned int lk;	/* lock held by this thread: 0 none, 1 read, 2 write */
	jmp_buf jb;		/* fault landing pad, see interpret() */
	jmp_buf exit;		/* path to exit the vm to */
	/* timers, private to each thread */
	struct timers timers;
};

/* staff mode may name every register (unless validation is compiled out) */
#ifdef UNSAFE_REGS
#define VM_STAFF_REGLIM 0xFFFFu
#else
#define VM_STAFF_REGLIM 64u
#endif
#define VM_USER_REGLIM 64u	/* the register array bound; which registers are usable is regmask's job */

/* r0-r63 as operands, minus r62 (the IDT base), which stays staff-only.
 * r63 (the stack pointer) is a legal operand in both modes */
#define VM_STAFF_REGMASK (~0ULL)
#define VM_USER_REGMASK (~0ULL & ~(1ULL << 62))

/* with NO_MEMGUARD there is only staff mode, and every mode check folds away */
#ifndef NO_MEMGUARD
#define VM_USER(vm) ((vm)->user)
#else
#define VM_USER(vm) 0
#endif

/* nonzero when a memory map is in effect. when it is not, every address is
 * used as is, and the checks that follow are the ones that always were */
#define MM_ACTIVE(vm) __builtin_expect((vm)->mm.cur.n != 0, 0)

void error (struct vm *vm);

static inline void faultargs (struct vm *vm, word a, word b, word c) {
	vm->fpend[0] = a;
	vm->fpend[1] = b;
	vm->fpend[2] = c;
}

/* failure paths of the register and memory checks. kept out of line:
 * the checks are inlined at every operand access, and these are not */
void regfail (struct vm *vm, word num) __attribute__((cold, noinline, noreturn));
void permfail (struct vm *vm, word address, dword count, word vaddr, dword vcount, byte need) __attribute__((cold, noinline, noreturn));
void fatal (struct vm *vm);

word mm_xlate_slow (struct vm *vm, word v);
dword mm_run (struct vm *vm, word v, dword count, word *p);
void mm_checkrange (struct vm *vm, word v, dword count, byte need);
void mm_checkperm (struct vm *vm, word v, dword count, byte need);
int mm_valid (struct vm *vm, word v, dword count);
int mm_permrange (struct vm *vm, word v, dword count, byte need);
int mm_permany (struct vm *vm, word v, dword count, byte need);
void mm_permset (struct vm *vm, word v, dword count, byte perm);
void mm_copy (struct vm *vm, word dst, word src, word count);
int mm_equal (struct vm *vm, word a, word b, word count);
dword mm_hdload (struct vm *vm, word v);
void mm_hdstore (struct vm *vm, word v, dword data);
void mm_map (struct vm *vm, word v, word count, word p);
void mm_save (struct vm *vm, word id);
void mm_restore (struct vm *vm, word id);
struct mmstate *mm_snapshot (const struct mmstate *src);
void mm_adopt (struct vm *vm, struct mmstate *snap);
void mm_free (struct vm *vm);
void vmdump (struct vm *vm);
const char *opcname (word opcode);

void setbit (word *reg, unsigned int bit);
void unsetbit (word *reg, unsigned int bit);
unsigned int checkbit (word value, unsigned int bit);
void wordcmp (word num0, word num1, word *reg);
void dwordcmp (dword num0, dword num1, word *reg);
void uwordcmp (word num0, word num1, word *reg);
void udwordcmp (dword num0, dword num1, word *reg);
void fpcmp (dword bits0, dword bits1, word *reg);

void interpret (struct vm *vm);
void interpret_single (struct vm *vm);	/* memory locks compiled out */
void interpret_multi (struct vm *vm);	/* memory locks always on */

void bwrite (struct vm *vm, word index, word bpos, byte value);
byte bread (struct vm *vm, word index, word bpos);

void bwrites (struct vm *vm, word baddr, byte value);
byte breads (struct vm *vm, word baddr);

void proginit (struct vm *vm, const char *program, unsigned long long programsize);
int vfsinit (struct vm *vm);
void intinit (struct vm *vm);

void vfsfree (struct vfs *vfs);

void vmprint (struct vm *vm, FILE *stream, const char *format, ...);

enum {
#define OPCODE(name, value, handler, operands) VMOPCODE_##name = value,
#include "opcodes.def"
#undef OPCODE
};

#endif
