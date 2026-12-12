CC = cc
LDFLAGS = -flto
CFLAGS = -O2 -pipe -Wall -Wextra -Ih ${LDFLAGS}
OBJDIR = ${.CURDIR}/objs
OUT = ${.CURDIR}/bin

CFLAGS_VM = -pthread -ffp-contract=off -fno-math-errno
LIBS_VM = -lm
CFLAGS_CC = -I./tools/cc
CFLAGS_AS = -I./tools/as

.if "${CC:M*gcc*}" != "" || "${CC:M*GCC*}" != ""
CFLAGS_VM += -fno-gcse -fno-crossjumping
.endif

.if defined(NO_MEMGUARD)
CFLAGS += -DNO_MEMGUARD
.endif

.if defined(REGS_UNSAFE)
CFLAGS += -DREGS_UNSAFE
.endif

${OUT}:
	mkdir -p ${OUT}

all: vm as cc
	cp tools/misc/asappnd.awk bin/asappnd
	cp tools/misc/compile.sh bin/compile
	cp tools/misc/faber.sh bin/faber
clean:
	rm -rf bin
	rm -rf objs

include Makefile-vm
include Makefile-as
include Makefile-cc
