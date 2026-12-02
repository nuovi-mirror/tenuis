#!/bin/sh
# ASOP='-finline N' ./bin/compile in.c out.bin   
# also runs the assembler optimizer and IR optimizer over the program, 
# libraries included

dir=$(pwd)
asop="-finline 80"

cat "$1" | ./bin/cpp \
	-ansi \
	-I"$dir/tools/cc/lib/libt/" \
	-I"$dir/tools/cc/lib/libt/h/" \
	-I"$dir/tools/cc/lib/libc/" \
	-I"$dir/tools/cc/lib/libc/h/" \
	| "$dir/bin/srctoir" \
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
	} | "$dir/bin/asappnd" \
	| "$dir/bin/asop" $asop \
	| "$dir/bin/as" > "$2"
