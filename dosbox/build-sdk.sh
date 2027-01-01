#!/usr/bin/env bash
# build-sdk.sh [arm32] [arm64]: dosbox.exe for the ports of PiXPSP1, with its SDK (obj/xp/sdk of a build tree,
# made by build/make-xpsdk.sh): Microsoft C of today with its own C++ library, linked to the msvcrt.dll of the
# system. Not by ../build.sh, whose headers are those of XP: their C++ library is too old for DOSBox.
# ../build.sh must have built sdl12, sdl12/main and sdl12/net in the same build tree before.
# Output: out/<port>/dosbox.exe. Objects are kept in out/<port>/obj; a source is compiled again when it, or
# any header, is newer, or the options changed.
#   PIXP_BUILD_ARM32, PIXP_BUILD_ARM64   the build trees (default ~/pixp-build/work/RASPI, .../work64/RASPI)
#   CJ=4                                 compiles at once
#   DYNREC=0                             without the recompiling core
#   NAME=dosbox                          the name of the program and of its directory of objects
set -euo pipefail
H="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; R="$(dirname "$H")"
[ $# -gt 0 ] || set -- arm32 arm64
NAME=${NAME:-dosbox}
st=0
for port in "$@"; do
    case $port in
    arm32) A=arm; B=${PIXP_BUILD_ARM32:-$HOME/pixp-build/work/RASPI} ;;
    arm64) A=arm64; B=${PIXP_BUILD_ARM64:-$HOME/pixp-build/work64/RASPI} ;;
    *) echo "usage: build-sdk.sh [arm32] [arm64]"; exit 2 ;;
    esac
    XL=$B/obj/xp/lib; SDK=$B/obj/xp/sdk; MSVC=${MSVC_DIR:-$(readlink -f "$B/../../nt35")/msvc}
    O=$H/out/$port; mkdir -p "$O/obj-$NAME" "$O/lib"
    [ -f "$SDK/lib/$A/xpcrt.lib" ] || { echo "build-sdk: no SDK for $port in $SDK (build/make-xpsdk.sh of PiXPSP1)"; exit 1; }
    # (dxguid and dinput are not in the SDK: those of the build tree)
    for l in pixpports/sdl12/sdl pixpports/sdl12/main/sdlmain pixpports/sdl12/net/sdlnet multimedia/directx/dxguid/dxguid dinput; do
        [ -f "$XL/$l.lib" ] || { echo "build-sdk: $XL/$l.lib is not built yet"; exit 1; }
        cp -u "$XL/$l.lib" "$O/lib/"
    done
    DEF=; [ "${DYNREC:-1}" != 0 ] || DEF=-DPIXP_NO_DYNREC
    docker run --rm -e A=$A -e port=$port -e NAME="$NAME" -e DEF="$DEF" -e CJ="${CJ:-4}" -v "$MSVC":/opt/msvc:ro -v "$SDK":/sdk:ro -v "$R":/src -w /src/dosbox \
        --entrypoint bash tenox7/msvc-arm32 -c '
set -u
export WINEDEBUG=-all O=out/$port/obj-$NAME
# (the wrapper of the image, which names the ARM tools, for the machine wanted)
if [ $A = arm64 ]; then
    T=/tmp/bin64; mkdir -p $T
    sed -e "s#bin/Host\$h/arm 2>#bin/Host\$h/arm64 2>#" -e "s#lib/arm)#lib/arm64)#" -e "s#/\$d/arm\"#/\$d/arm64\"#" /usr/local/bin/wine-msvc > $T/wine-msvc
    for t in cl link; do printf "#!/bin/sh\nexec %s/wine-msvc %s \"\$@\"\n" $T $t > $T/$t; done
    chmod +x $T/*; export PATH=$T:$PATH
fi
# (msvcrt.dll has these under the underscore names alone)
NAMES=; for n in access chdir chsize execlp execvp fileno getcwd isatty mkdir putenv rmdir strdup stricmp strlwr strnicmp strupr unlink; do NAMES="$NAMES -D$n=_$n"; done
export CF="-nologo -c -MT -O2 -Gy -GS- -EHsc -GR -Zc:threadSafeInit- -W1 -wd4996 -D_WIN32_WINNT=0x0501 -DWINVER=0x0501 -DWIN32 -D_WINDOWS -D_CRT_SECURE_NO_WARNINGS -D_CRT_NONSTDC_NO_WARNINGS -D_WINSOCK_DEPRECATED_NO_WARNINGS -DNDEBUG $NAMES $DEF -Isrc/platform/pixp -Iinclude -Isrc/platform/visualc -Isrc -I../sdl12/include -I../sdl12/net"
newest=$(find include src ../sdl12/include -name "*.h" ! -path "src/cpu/core_dyn*" ! -name dyn_cache.h -printf "%T@ %p\n" | sort -n | tail -1 | cut -d" " -f2-)
[ "$(cat $O/flags 2>/dev/null)" = "$CF" ] || { rm -f $O/*.obj; echo "$CF" > $O/flags; }
one() {
    s=$1 o=$O/$(echo ${1%.*} | tr / _)
    case $s in
    *.rc) rc -nologo -Isrc -fo $o.res $s > $o.log 2>&1 < /dev/null || { echo "CC FAIL $s"; tr -d "\r" < $o.log; } ;;
    *) cl $CF -Fo$o.obj $s > $o.log 2>&1 < /dev/null || { rm -f $o.obj; echo "CC FAIL $s"; grep -m8 -E "error|fatal" $o.log | tr -d "\r"; } ;;
    esac
}
export -f one
all=$(grep -v "^#" sources.lst); todo=; objs=
for s in $all; do
    o=$O/$(echo ${s%.*} | tr / _); case $s in *.rc) o=$o.res ;; *) o=$o.obj ;; esac
    objs="$objs $o"
    [ -f $o ] && [ $o -nt $s ] && [ $o -nt "$newest" ] && { [ $s != src/cpu/core_dynrec.cpp ] || [ -z "$(find src/cpu -name "*.h" -newer $o)" ]; } || { rm -f $o; todo="$todo $s"; }
done
echo ">> $port: $(echo $todo | wc -w) of $(echo $all | wc -w) to compile"
cl > /dev/null 2>&1 < /dev/null
[ -z "$todo" ] || printf "%s\n" $todo | xargs -P $CJ -I{} bash -c "one {}"
st=0; for o in $objs; do [ -f $o ] || st=1; done
if [ $st = 0 ]; then
    X=; [ $A = arm64 ] || X=msvcrtxp.lib
    LIB="Z:\\sdk\\lib\\$A;$(echo "Z:$(ls -d /opt/msvc/VC/Tools/MSVC/*/lib/$A | tail -1)" | tr / "\\\\")" link -nologo -machine:$A -nodefaultlib -opt:ref -opt:icf \
        -subsystem:windows -entry:WinMainCRTStartup -map:out/$port/$NAME.map -out:out/$port/$NAME.exe $objs out/$port/lib/*.lib \
        winmm.lib ddraw.lib dsound.lib opengl32.lib wsock32.lib iphlpapi.lib libcpmt.lib xpcrt.lib msvcrt.lib $X kernel32.lib user32.lib gdi32.lib advapi32.lib shell32.lib ole32.lib uuid.lib \
        > $O/link.log 2>&1 < /dev/null || { echo "LINK FAILED"; grep -E "error|warning" $O/link.log | tr -d "\r" | cut -c1-240 | head -30; rm -f out/$port/$NAME.exe; st=1; }
fi
# (the versions of XP: the linker writes 6.02 at least for these machines, and XP runs nothing above its own)
[ $st != 0 ] || perl -e "open(F, q(+<), shift) or die; binmode F; read(F, \$h, 4096); \$pe = unpack(q(V), substr(\$h, 0x3c, 4)); for \$at (40, 48) { seek(F, \$pe + 24 + \$at, 0); print F pack(q(vv), 5, 1); } close F" out/$port/$NAME.exe
wineserver -k 2>/dev/null
chown -R --reference=sources.lst out
exit $st' && echo "OK   $port  $(ls -l "$O/$NAME.exe" | awk '{print $5}') bytes, $O/$NAME.exe" || { echo "FAIL $port"; st=1; }
done
exit $st
