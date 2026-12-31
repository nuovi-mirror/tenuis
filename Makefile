CC = cc
CFLAGS = -O2 -pipe -Wall -Wextra -Ih
LDFLAGS = -flto

FABER = faber
FFLAGS = -O2 -std=tenuis

FFLAGS_IRA = -Itools/ira/h/

OBJDIR = ${.CURDIR}/objs
OUT = ${.CURDIR}/bin
LIBDIR = ${.CURDIR}/lib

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

.if defined(UNSAFE_REGS)
CFLAGS += -DUNSAFE_REGS
.endif

${OUT}:
	mkdir -p ${OUT}

all: lib static shared vm as disas cc ira extra ${OUT}

extra: ${OUT}
	cp tools/misc/asappnd.awk bin/asappnd
	cp tools/misc/faber.sh bin/faber
clean:
	rm -rf bin
	rm -rf objs
	rm -rf lib

include Makefile-vm
include Makefile-as
include Makefile-cc
include Makefile-ira
