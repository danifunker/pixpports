#!/usr/bin/env bash
# build.sh [arm32] [arm64]: frhed, the free hex editor (the line that Jochen Neubeck keeps for WinMerge 2011), for the ports of PiXPSP1, with
# Microsoft C in a container (../common/ms.sh). The source is fetched once and its commit checked; patches/*.diff go over it.
# Output: out/<port>/frhed/       (from the beginning: delete out/src and out/<port> first)
set -euo pipefail
H="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; cd "$H"; . ../common/ms.sh; COMMIT=bf51beb57312b2130108fa326f21c8ca4732a052
[ $# -gt 0 ] || set -- arm32 arm64
G=out/dl/frhed
if [ ! -d $G/.git ]; then
    git init -q $G; git -C $G fetch -q --depth 1 https://github.com/datadiode/frhed.git $COMMIT; git -C $G -c advice.detachedHead=false checkout -q FETCH_HEAD
fi
[ "$(git -C $G rev-parse HEAD)" = $COMMIT ] || { echo "frhed: $G is not at $COMMIT"; exit 1; }
if [ ! -f out/src/.ready ]; then
    mkdir -p out/src; git -C $G archive HEAD | tar x -C out/src; for p in patches/*.diff; do [ ! -f "$p" ] || patch -d out/src -p1 --binary -s < "$p"; done; cp src/gen-versioninfo.h out/src/; touch out/src/.ready
fi
for port in "$@"; do
    D=out/$port/frhed; mkdir -p out/$port/obj $D
    MSD=frhed ms $port make -k --no-print-directory -j${CJ:-6} -f src/Makefile
    cp out/src/Docs/Users/{ChangeLog.txt,Contributors.txt,History.txt,Sample.tpl,Frhed.chm} $D/; cp out/src/LICENSE* out/src/COPYING* README.PIXP.md $D/ 2> /dev/null || true
done
