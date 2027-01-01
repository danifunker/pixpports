#!/usr/bin/env bash
# build.sh [arm32] [arm64]: Notepad++ 7.9.2 (the last version for Windows XP) for the ports of PiXPSP1, with its SDK
# (obj/xp/sdk of a build tree, made by build/make-xpsdk.sh there). The sources, Notepad++'s with the Scintilla it
# carries and the regular expressions of Boost 1.70, are fetched once and checked; patches/*.diff go over them.
# Output: out/<port>/Notepad++/ (the program's directory); ../nsis/build.sh makes the installer of it.
#   PIXP_BUILD_ARM32, PIXP_BUILD_ARM64   the build trees (default ~/pixp-build/work/RASPI, .../work64/RASPI)
#   CLEAN=1                              from the beginning
#   CJ=5                                 compiles at once
set -euo pipefail
H="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; cd "$H"
COMMIT=0762af5ce2d7ebe797a19a29034e3dc91a355549     # v7.9.2
[ $# -gt 0 ] || set -- arm32 arm64
mkdir -p out/dl
if [ ! -d out/dl/npp/.git ]; then
    git init -q out/dl/npp; git -C out/dl/npp fetch -q --depth 1 https://github.com/notepad-plus-plus/notepad-plus-plus.git $COMMIT
    git -C out/dl/npp -c advice.detachedHead=false checkout -q FETCH_HEAD
fi
[ "$(git -C out/dl/npp rev-parse HEAD)" = $COMMIT ] || { echo "notepadpp: out/dl/npp is not at $COMMIT"; exit 1; }
if [ ! -f out/dl/boost/boost/regex.hpp ]; then
    T=boost_1_70_0.tar.bz2
    [ -f out/dl/$T ] || curl -fsSL -o out/dl/$T https://archives.boost.io/release/1.70.0/source/$T
    echo "430ae8354789de4fd19ee52f3b1f739e1fba576f0aded0897c3c2bc00fb38778  out/dl/$T" | sha256sum -c --quiet - || { rm -f out/dl/$T; exit 1; }
    mkdir -p out/dl/boost; tar -xjf out/dl/$T -C out/dl/boost --strip-components=1 boost_1_70_0/boost boost_1_70_0/libs/regex/src boost_1_70_0/LICENSE_1_0.txt
fi
# (ARM has one calling convention: the specialisations for the others say the same thing again there)
sed -i 's/^#ifndef _M_AMD64$/#if !defined(_M_AMD64) \&\& !defined(_M_ARM) \&\& !defined(_M_ARM64)/' out/dl/boost/boost/type_traits/detail/is_function_cxx_11.hpp
for port in "$@"; do
    case $port in
    arm32) A=arm; B=${PIXP_BUILD_ARM32:-$HOME/pixp-build/work/RASPI} ;;
    arm64) A=arm64; B=${PIXP_BUILD_ARM64:-$HOME/pixp-build/work64/RASPI} ;;
    *) echo "usage: build.sh [arm32] [arm64]"; exit 2 ;;
    esac
    SDK=$B/obj/xp/sdk; MSVC=${MSVC_DIR:-$(readlink -f "$B/../../nt35")/msvc}; O=out/$port; S=$O/src
    [ -f "$SDK/lib/$A/xpcrt.lib" ] || { echo "notepadpp: no SDK for $port in $SDK (build/make-xpsdk.sh of PiXPSP1)"; exit 1; }
    [ -z "${CLEAN:-}" ] || rm -rf "$S" "$O/obj"
    if [ ! -f "$S/.ready" ]; then
        rm -rf "$S"; mkdir -p "$S"; git -C out/dl/npp archive HEAD | tar -x -C "$S"
        for p in patches/*.diff; do [ ! -f "$p" ] || patch -d "$S" -p1 --binary -s < "$p"; done
        touch "$S/.ready"
    fi
    mkdir -p "$O/obj"
    docker run --rm --network none -e A=$A -e O=/src/$O -e CJ="${CJ:-5}" -v "$MSVC":/opt/msvc:ro -v "$SDK":/sdk:ro -v "$H":/src -w "/src/$S" \
        -e OWN="$(id -u):$(id -g)" --entrypoint bash tenox7/msvc-arm32 /src/build-in.sh
    # the program's directory, as Notepad++'s own installer lays it out (no updater and no plug-in list: both fetch
    # programs for PCs)
    D="$O/Notepad++"; P=$S/PowerEditor; mkdir -p "$D"/{localization,autoCompletion,functionList,themes,userDefineLangs,plugins}
    cp $P/src/{langs.model,stylers.model,shortcuts,contextMenu}.xml $P/bin/{change.log,readme.txt} "$D/"; cp $S/LICENSE "$D/license.txt"
    cp $P/installer/nativeLang/*.xml "$D/localization/"; cp $P/installer/APIs/*.xml "$D/autoCompletion/"; cp $P/installer/functionList/*.xml "$D/functionList/"
    cp $P/installer/themes/*.xml "$D/themes/"; cp $P/bin/userDefineLangs/*.xml "$D/userDefineLangs/"; cp README.PIXP.md "$D/"
done
