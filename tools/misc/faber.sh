#!/bin/sh

set -e
cmd="$0"

root=${TENUIS_ROOT:-$(cd "$(dirname "$0")/.." && pwd)}
b=$root/bin L=$root/tools/cc/lib
t=$(mktemp -d); trap 'rm -rf "$t"' EXIT
die() { echo "$cmd: $*" >&2; exit 1; }
magic='/* tenuis-object 1 */'
abs() { echo "$(cd "$(dirname "$1")" && pwd)/$(basename "$1")"; }

symmap='' out='' stop='' inl=80 reg='' unr_o=2 unr_f='' umax=48 ansi=-ansi lenient=-flenient-convert incs='' compile='' free=''
: > "$t/defs"; : > "$t/undefs"; : > "$t/body"; : > "$t/srcs"; : > "$t/user.asm"; : > "$t/u.asm"; : > "$t/user.ir"

add_src() {	# record an included source once; returns 1 if already seen
	if grep -qxF "$1" "$t/srcs"; then
		echo "$cmd: warning: $1 given twice, compiling once" >&2
		return 1
	fi

	echo "$1" >> "$t/srcs"
}

while [ $# -gt 0 ]; do
	a=$1; shift
	case $a in -[oIDU]) [ $# -gt 0 ] || die "missing argument to $a"; a=$a$1; shift ;; esac
	case $a in
		-o*)    out=${a#-o} ;;
		-I*)    d=${a#-I}; [ -d "$d" ] && d=$(cd "$d" && pwd); incs="$incs -I$d" ;;
		-D*=*)  a=${a#-D}; printf '#define %s %s\n' "${a%%=*}" "${a#*=}" >> "$t/defs"
			echo "#undef ${a%%=*}" >> "$t/undefs" ;;
		-D*)    echo "#define ${a#-D} 1" >> "$t/defs"; echo "#undef ${a#-D}" >> "$t/undefs" ;;
		-U*)    echo "#undef ${a#-U}" >> "$t/defs" ;;
		-c)     compile=1 ;;
		-E|-S|-R) stop=$a ;;
		-O0)    inl=0 reg=-n unr_o=0 ;;
		-O1|-Os|-Og) inl=0 unr_o=0 ;;
		-O3|-Ofast) inl=512 unr_o=3 umax=256 ;;
		-O*)    inl=128 unr_o=2 ;;
		-funroll-loops) unr_f=2 ;;
		-funroll-all-loops) unr_f=3 ;;
		-fno-unroll-loops) unr_f=0 ;;
		-funroll-level=*)
			unr_f=${a#*=}
			case $unr_f in [0-4]) ;; *) die "$a: the level is 0 to 4" ;; esac
			;;
		-fmax-unrolled-loops=*)
			umax=${a#*=}
			case $umax in ''|*[!0-9]*) die "$a: expected a number of loops" ;; esac
			;;
		-fno-ansi|-std=tenuis) ansi=''; [ "$lenient" = -flenient-convert ] && lenient='' ;;
		-ansi|-std=*) ansi=-ansi; [ -z "$lenient" ] && lenient=-flenient-convert ;;
		-fpermissive) lenient=-fextra-lenient-convert ;;
		-ffreestanding) free=1 ;;
		-fsymbol-map=*)
			symmap=${a#*=}
			[ -n "$symmap" ] || die "$a: missing file name"
			;;
		-g*|-W*|-w|-pedantic*|-pipe|-m*|-fPIC|-fpic) ;;
		-l*|-L*|-shared) die "$a: unsupported, Tenuis has no libraries to link" ;;
		*.c)
			[ -f "$a" ] || die "$a: no such file"
			p=$(abs "$a")
			add_src "$p" && echo "#include \"$p\"" >> "$t/body"
			;;
		*.o)
			[ -f "$a" ] || die "$a: no such file"
			[ "$(head -n 1 "$a")" = "$magic" ] || die "$a: not a valid tenuis object; rebuild it"
			p=$(sed -n 's/^#include "\(.*\)"$/\1/p' "$a")
			[ -f "$p" ] || die "$a: its source $p no longer exists"
			add_src "$p" && cat "$a" >> "$t/body"
			incs="$incs $(sed -n 's|^/\* tenuis-I: \(.*\) \*/$|-I\1|p' "$a" | tr '\n' ' ')"
			;;
		*.ir)
			[ -f "$a" ] || die "$a: no such file"
			cat "$a" >> "$t/user.ir"
			;;
		*.asm|*.s)
			[ -f "$a" ] || die "$a: no such file"
			printf '\nzerokeep\n' >> "$t/user.asm"
			cat "$a" >> "$t/user.asm"
			;;
		*)
			die "usage: $cmd [-c] [-o out] [-I dir] [-D n[=v]] [-U n] [-E|-S|-R] [-O0..3|-Os] [-funroll-loops|-funroll-all-loops|-fno-unroll-loops] [-funroll-level=0..4] [-fmax-unrolled-loops=n] [-fno-ansi] [-fpermissive] [-ffreestanding] [-fsymbol-map=file] file.c|file.o|file.ir|file.asm|file.s..."
			;;
	esac
done

[ -s "$t/srcs" ] || [ -s "$t/user.ir" ] || [ -s "$t/user.asm" ] || die "no input files"

cpp() {	# cpp FILE > out
	# shellcheck disable=SC2086
	"$b/cpp" $ansi $incs -I"$L/libt/" -I"$L/libt/h/" -I"$L/libc/" -I"$L/libc/h/" \
		-I"$L/libsors/" -I"$L/libsors/h/" -I"$L/libgfx/" -I"$L/libgfx/h/" \
		-I"$L/libsonus/" -I"$L/libsonus/h/" -I./ "$1"
}

if [ -n "$compile" ]; then
	n=$(wc -l < "$t/srcs")
	[ -n "$out" ] && [ "$n" -gt 1 ] && die "cannot specify -o with -c and multiple files"
	[ -s "$t/user.asm" ] && echo "$cmd: warning: .asm/.s inputs are ignored with -c" >&2

	while read -r p; do
		o=${out:-$(basename "${p%.*}").o}
		{
			echo "$magic"
			for d in $incs; do echo "/* tenuis-I: ${d#-I} */"; done
			cat "$t/defs"
			echo "#include \"$p\""
			cat "$t/undefs"
		} > "$t/obj"

		cpp "$t/obj" > "$t/obj.i"
		# shellcheck disable=SC2086
		"$b/srctoir" $lenient < "$t/obj.i" > /dev/null
		cp "$t/obj" "$o"
	done < "$t/srcs"
	exit 0
fi

emit() {
	if [ -n "$out" ]; then
		cp "$1" "$out"
	else
		cat "$1"
	fi
	exit 0
}

[ "$stop" = -E ] && [ ! -s "$t/srcs" ] && die "-E requires at least one C source file"
[ "$stop" = -R ] && [ ! -s "$t/srcs" ] && [ ! -s "$t/user.ir" ] && die "-R requires a C or IR input"

if [ -s "$t/srcs" ] || [ -s "$t/user.ir" ]; then
	: > "$t/u.ir"
	if [ -s "$t/srcs" ]; then
		cat "$t/defs" "$t/body" > "$t/u.c"
		cpp "$t/u.c" > "$t/u.i"

		[ "$stop" = -E ] && emit "$t/u.i"

		# shellcheck disable=SC2086
		"$b/srctoir" $lenient < "$t/u.i" > "$t/u.ir"
	fi
	cat "$t/user.ir" >> "$t/u.ir"

	unr=${unr_f:-$unr_o}
	iropf=''
	if [ "$unr" != 0 ]; then
		iropf="-u $unr -m $umax"
	fi
	# shellcheck disable=SC2086
	"$b/irop" $iropf < "$t/u.ir" > "$t/o.ir"
	[ "$stop" = -R ] && emit "$t/o.ir"
	# shellcheck disable=SC2086
	"$b/irtoasm" $reg < "$t/o.ir" > "$t/u.asm"
fi

# runtime routines, unless freestanding
if [ -z "$free" ] && [ -s "$t/u.asm" ]; then
	while read -r f; do
		case $f in ''|'#'*) continue ;; esac
		cat "$root/$f"
	done < "$root/tools/cc/lib/runtime.list" > "$t/rt.asm"
fi

# the compiled code, the runtime, then any user .asm
if [ -s "$t/u.asm" ] || [ -s "$t/rt.asm" ] || [ -s "$t/user.asm" ]; then
	parts=''
	[ -s "$t/u.asm" ]    && parts="$parts $t/u.asm"
	[ -s "$t/rt.asm" ]   && parts="$parts $t/rt.asm"
	[ -s "$t/user.asm" ] && parts="$parts $t/user.asm"
	# shellcheck disable=SC2086
	"$b/asappnd" $parts > "$t/m.asm"
else
	: > "$t/m.asm"
fi

if [ -s "$t/u.asm" ]; then
	"$b/asop" -finline "$inl" < "$t/m.asm" > "$t/f.asm"
else
	# asm-only; leave it alone
	cp "$t/m.asm" "$t/f.asm"
fi

[ "$stop" = -S ] && emit "$t/f.asm"

if [ -n "$symmap" ]; then
	"$b/as" -s "$symmap" < "$t/f.asm" > "$t/out.bin"
else
	"$b/as" < "$t/f.asm" > "$t/out.bin"
fi
cp "$t/out.bin" "${out:-a.out}"
