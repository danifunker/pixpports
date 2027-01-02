#!/usr/bin/env bash
# build.sh [arm32] [arm64]: WinDirStat 1.1.2 (the last before its rewrite) for the ports of PiXPSP1, against XP's own MFC (mfc42u.dll, which the
# ports have), with the kit of PiXPSP1's tools/apps64 (Microsoft C under Wine, in a container: APPS64.md there). The source is fetched once and its
# commit checked; patches/*.diff go over it. Output: out/<port>/WinDirStat/       (from the beginning: delete out/src and out/<port> first)
#   PIXPSP1     the PiXPSP1 checkout (default ~/repos/PiXPSP1)
set -euo pipefail
H="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; cd "$H"; COMMIT=d100123bc36d7434caab7aa55476d619a957d710     # release/v1.1.2
[ $# -gt 0 ] || set -- arm32 arm64
G=out/dl/windirstat
if [ ! -d $G/.git ]; then
    git init -q $G; git -C $G fetch -q --depth 1 https://github.com/windirstat/windirstat.git $COMMIT; git -C $G -c advice.detachedHead=false checkout -q FETCH_HEAD
fi
[ "$(git -C $G rev-parse HEAD)" = $COMMIT ] || { echo "windirstat: $G is not at $COMMIT"; exit 1; }
if [ ! -f out/src/.ready ]; then
    mkdir -p out/src; git -C $G archive HEAD | tar x -C out/src; for p in patches/*.diff; do patch -d out/src -p1 --binary -s < "$p"; done; touch out/src/.ready
fi
for port in "$@"; do
    case $port in arm32) C=arm ;; arm64) C=arm64 ;; *) echo "usage: build.sh [arm32] [arm64]"; exit 2 ;; esac
    O=$H/out/$port/obj; D=$H/out/$port/WinDirStat; mkdir -p "$O" "$D"
    A64_CPU=$C "${PIXPSP1:-$HOME/repos/PiXPSP1}/tools/apps64/a64.sh" "make -k --no-print-directory -j${CJ:-6} -f src/Makefile S=$H/out/src H=$H O=$O ERRS=${ERRS:-3}"
    # (the versions of XP: the linker writes 6.02 at least for these machines; a64.sh corrects the newest files alone, which two builds at once confuse)
    for f in "$O"/windirstat.exe "$O"/wdsr*.dll; do
        perl -e 'open(F, "+<", shift) or die; binmode F; read(F, $h, 4096); $pe = unpack("V", substr($h, 0x3c, 4)); for $at (40, 48) { seek(F, $pe + 24 + $at, 0); print F pack("vv", 5, 1); } close F' "$f"
    done
    cp "$O"/windirstat.exe "$O"/wdsr*.dll "$D/"; cp out/src/windirstat/res/license.txt README.PIXP.md "$D/"
    echo "OK   $(stat -c %s "$D/windirstat.exe") bytes, $D/windirstat.exe"
done
