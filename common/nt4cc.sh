# nt4cc.sh (sourced): C for the ports of PiXPSP1 by clang, with the tools, XP headers and C libraries of ruststdwinnt4.
# What XP lacks for more than one program is there (crt/xp): its headers are in $XPI ($XPI/wrap: in place of Windows' own),
# its library is $XPLIB. Only what a single program needs is in that program's src/.
NT4="$(cd "${RUSTSTDWINNT4:-$(dirname "${BASH_SOURCE[0]}")/../../ruststdwinnt4}" && pwd)"
NT4CC="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
CC4=$NT4/tools/x86/nt4-gcc AR4=$NT4/tools/x86/nt4-ar
XPI=$NT4/crt/xp/include
# (ruststdwinnt4.commit: the oldest ruststdwinnt4 these ports build with; a copy without git is only looked at for crt/xp)
NT4NEED=$(cat "$NT4CC/ruststdwinnt4.commit")
[ -d "$XPI" ] && { ! git -C "$NT4" rev-parse -q --verify HEAD > /dev/null 2>&1 || git -C "$NT4" merge-base --is-ancestor "$NT4NEED" HEAD 2> /dev/null; } ||
    { echo "$NT4 is too old: ruststdwinnt4 of $NT4NEED or later is needed (git pull there)"; exit 1; }
export PYTHONDONTWRITEBYTECODE=1
fetch() {   # FILE URL SHA256
    mkdir -p "$(dirname "$1")"; [ -f "$1" ] || curl -fsSL -o "$1" "$2"
    echo "$3  $1" | sha256sum -c --quiet - || { mv "$1" "$1.bad"; echo "$1 is not the file expected (see $1.bad)"; exit 1; }
}
nt4arch() { # arm32 | arm64: the port the functions below build for
    case $1 in arm32) export NT4_ARCH=xp-arm ;; arm64) export NT4_ARCH=xp-arm64 ;; *) echo "usage: build.sh [arm32] [arm64]"; exit 2 ;; esac
    "$NT4/tools/mkimplibs.sh" $NT4_ARCH > /dev/null; "$NT4/crt/build.sh" $NT4_ARCH > /dev/null
    XPLIB=$NT4/target/crt/$NT4_ARCH/xpcompat.lib
}
obj_name() { echo "${1%.*}" | tr / _ | sed 's/.*out_src_//; s/^[._]*//; s/$/.obj/'; }
cc_one() { # OBJDIR FLAGS SOURCE: the object is named by the source's directory and name
    local o; o=$1/$(obj_name "$3")
    [ "$o" -nt "$3" ] && [ "$o" -nt "$1/flags" ] && return 0
    # (the C library's functions themselves: clang is not to make pow(2, x) in exp2 a call of exp2)
    local x=; case $3 in */src/getopt.c) x=-fno-builtin ;; esac
    "$CC4" -c $2 $x -Werror=implicit-function-declaration -o "$o" "$3" 2> "$o.log" || { rm -f "$o"; echo "CC FAIL $3"; grep -m${ERRS:-3} -E "error" "$o.log" | cut -c1-240; return 1; }
}
export -f cc_one obj_name; export CC4
cc_all() {  # OBJDIR FLAGS SOURCE...
    local d=$1 f=$2; shift 2; mkdir -p $d; [ "$(cat $d/flags 2> /dev/null)" = "$f" ] || echo "$f" > $d/flags
    # (a header of ours that is newer: all again)
    local h; for h in "$NT4CC/nt4cc.sh" "$XPI"/*.h "$XPI"/wrap/*.h src/*.h; do [ ! "$h" -nt $d/flags ] || touch $d/flags; done
    # (objects of sources that are no longer among them go: archive takes all there are)
    local o; for o in $(export LC_ALL=C; comm -23 <(cd "${d:?}"; ls | grep '\.obj$' | sort) <(for o in "$@"; do obj_name "$o"; done | sort)); do rm -f "${d:?}/$o"; done
    printf '%s\n' "$@" | xargs -P "${CJ:-6}" -I{} bash -c 'cc_one "$0" "$1" "$2"' $d "$f" {} || FAILED=1
}
archive() { rm -f "$1"; "$AR4" rcs "$1" "$2"/*.obj; }
link_exe() { # EXE OBJECTS LIBRARIES...   (DEFS: a directory with what each DLL has, if it is not the tools' own)
    [ -z "${FAILED:-}" ] || { echo "not linked: $1"; exit 1; }
    "$CC4" -o "$@" "$XPLIB" -Xlinker -nodefaultlib:uuid.lib 2> "$1.log" || { echo "LINK FAIL $1"; grep -oE "undefined symbol: .*|error: .*" "$1.log" | sort -u | head -${LERRS:-40}; exit 1; }
    rm -f "$1.log" "${1%.exe}.lib"
    local a=arm64; [ $NT4_ARCH = xp-arm64 ] || a=arm
    python3 "$NT4/tools/peinfo.py" "$1" --defs "${DEFS:-$NT4/imports/xp-$a}" --system "Windows XP SP1" --max-version 5.1 > "$1.pe" 2>&1 || { grep ERROR "$1.pe"; exit 1; }
    rm -f "$1.pe"; echo "OK   $(stat -c %s "$1") bytes, $1"
}
NT4_RC=${NT4_RC:-$(command -v llvm-rc llvm-rc-18 || echo /usr/lib/llvm-18/bin/llvm-rc)}
