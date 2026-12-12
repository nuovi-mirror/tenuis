#!/bin/sh

while getopts "aib:fR" opt; do
	case "$opt" in
		a) # ANSI mode
			fcpp="${fcpp} -ansi"
			fsrctoir="${fsrctoir} -flenient-convert"
			;;
		i) # implicit conversions
			fsrctoir="${fsrctoir} -fextra-lenient-convert"
			;;
		b) # set the base directory
			dir="$OPTARG"
			;;
		f) # aggressive optimization
			fasop="${fasop:--finline 250}"
			;;
		R) # keep every variable in memory (no register allocation)
			firtoasm="${firtoasm} -n"
			;;
	esac
done

dir="${dir:-$(pwd)}"
fasop="${fasop:--finline 80}"
shift $((OPTIND - 1))

"$dir/bin/cpp" $fcpp \
	-I"$dir/tools/cc/lib/libt/" \
	-I"$dir/tools/cc/lib/libt/h/" \
	-I"$dir/tools/cc/lib/libc/" \
	-I"$dir/tools/cc/lib/libc/h/" \
	-I"$dir/tools/cc/lib/libsors/" \
	-I"$dir/tools/cc/lib/libsors/h/" \
	-I"./" \
	"$1" \
	| "$dir/bin/srctoir" $fsrctoir \
	| "$dir/bin/irop" $firop \
	| "$dir/bin/irtoasm" $firtoasm \
	| {
		cat
		cat "$dir/tools/cc/lib/libt/start/start2.asm"
#		cat "$dir/tools/cc/lib/libt/start/mon.asm"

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

		cat "$dir/tools/cc/lib/libt/vfs/rvfsopen.asm"
		cat "$dir/tools/cc/lib/libt/vfs/rvfsclose.asm"
		cat "$dir/tools/cc/lib/libt/vfs/rvfsread.asm"
		cat "$dir/tools/cc/lib/libt/vfs/rvfswrite.asm"

		cat "$dir/tools/cc/lib/libsors/fortuitus/fortuitus_buff.asm"
		cat "$dir/tools/cc/lib/libsors/nullam/sha256.asm"

		cat "$dir/tools/cc/lib/libc/setjmp/setjmp.asm"
	} | "$dir/bin/asappnd" $fasappnd \
	| "$dir/bin/asop" $fasop \
	| "$dir/bin/as" $fas > "$2"
