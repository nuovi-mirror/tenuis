#!/bin/sh

dir=$(pwd)
fasop="-finline 80"
fsrctoir="-flenient-convert"

cat "$1" | ./bin/cpp \
	-ansi \
	-I"$dir/tools/cc/lib/libt/" \
	-I"$dir/tools/cc/lib/libt/h/" \
	-I"$dir/tools/cc/lib/libc/" \
	-I"$dir/tools/cc/lib/libc/h/" \
	-I"$dir/tools/cc/lib/libsors/" \
	-I"$dir/tools/cc/lib/libsors/h/" \
	| "$dir/bin/srctoir" $fsrctoir \
	| "$dir/bin/irop" \
	| "$dir/bin/irtoasm" \
	| {
		cat
		cat "$dir/tools/cc/lib/libt/memory/copymem.asm"
		cat "$dir/tools/cc/lib/libt/memory/cmpmem.asm"
		cat "$dir/tools/cc/lib/libt/stdio/riowrite.asm"
		cat "$dir/tools/cc/lib/libt/stdio/rioread.asm"
		cat "$dir/tools/cc/lib/libt/error/vmhalt.asm"
		cat "$dir/tools/cc/lib/libt/vm/readword.asm"
		cat "$dir/tools/cc/lib/libt/vm/writeword.asm"
		cat "$dir/tools/cc/lib/libt/vm/fgoto.asm"
		cat "$dir/tools/cc/lib/libt/vm/readpc.asm"
		cat "$dir/tools/cc/lib/libt/vm/vmpush.asm"
		cat "$dir/tools/cc/lib/libt/vm/vmpop.asm"
		cat "$dir/tools/cc/lib/libsors/fortuitus/fortuitus_buff.asm"
		cat "$dir/tools/cc/lib/libsors/nullam/sha256.asm"
	} | "$dir/bin/asappnd" \
	| "$dir/bin/asop" $fasop \
	| "$dir/bin/as" > "$2"
