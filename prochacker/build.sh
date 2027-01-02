#!/usr/bin/env bash
# build.sh [arm32] [arm64]: Process Hacker 2.39, the main program, for the ports of PiXPSP1, with Microsoft C in a container (../common/ms.sh).
# The source is fetched once and its commit checked; patches/*.diff go over it. Its plug-ins and its kernel driver are not built.
# Output: out/<port>/ProcessHacker/       (from the beginning: delete out/src and out/<port> first)
set -euo pipefail
H="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; cd "$H"; . ../common/ms.sh; COMMIT=4310de8c43f7600e344b789ffabad79b79878f6a
[ $# -gt 0 ] || set -- arm32 arm64
G=out/dl/systeminformer
if [ ! -d $G/.git ]; then
    git init -q $G; git -C $G fetch -q --depth 1 https://github.com/winsiderss/systeminformer.git $COMMIT; git -C $G -c advice.detachedHead=false checkout -q FETCH_HEAD
fi
[ "$(git -C $G rev-parse HEAD)" = $COMMIT ] || { echo "prochacker: $G is not at $COMMIT"; exit 1; }
if [ ! -f out/src/.ready ]; then
    mkdir -p out/src; git -C $G archive HEAD phlib phnt ProcessHacker CHANGELOG.txt COPYRIGHT.txt LICENSE.txt README.md | tar x -C out/src
    for p in patches/*.diff; do patch -d out/src -p1 --binary -s < "$p"; done; touch out/src/.ready
fi
# the C files that each project names
list() { grep -o 'ClCompile Include="[^"]*\.c"' "out/src/$1/$2" | cut -d'"' -f2 | tr '\\' / | sed "s|^|$1/|" | LC_ALL=C sort -u; }
list phlib phlib.vcxproj > out/phlib.txt; list ProcessHacker ProcessHacker.vcxproj > out/app.txt
for port in "$@"; do
    D=out/$port/ProcessHacker; mkdir -p out/$port/obj $D
    MSD=prochacker ms $port make -k --no-print-directory -j${CJ:-6} -f src/Makefile
    cp out/src/{CHANGELOG,COPYRIGHT,LICENSE}.txt README.PIXP.md $D/
done
